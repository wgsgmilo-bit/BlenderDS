#include "render.h"

#include <math.h>
#include <string.h>

#include "gfx.h"
#include "mesh.h"

static Mesh s_mesh[SHAPE_COUNT];
static float s_zbuf[VIEW_W * VIEW_H];
static u8 s_canvas[VIEW_W * VIEW_H * 3];
static u8 *s_fb;

static const u32 PALETTE[8] = {
    0xF28620, // orange
    0x3D8BFD, // blue
    0x4CAF50, // green
    0xE0453A, // red
    0xB0B6BF, // grey
    0xF2F4F8, // white
    0x9C6ADE, // purple
    0xF2C230, // yellow
};

static const char *SHAPE_NAMES[SHAPE_COUNT] = { "CUBE", "SPHERE", "CONE", "PLANE" };

const char *render_shape_name(int shape)
{
    if (shape < 0 || shape >= SHAPE_COUNT)
        return "?";
    return SHAPE_NAMES[shape];
}

static int project(const M4 *m, V3 p, V3 *out)
{
    float x = m->m[0] * p.x + m->m[1] * p.y + m->m[2] * p.z + m->m[3];
    float y = m->m[4] * p.x + m->m[5] * p.y + m->m[6] * p.z + m->m[7];
    float w = m->m[12] * p.x + m->m[13] * p.y + m->m[14] * p.z + m->m[15];
    if (w <= 0.05f)
        return 0;
    float inv = 1.0f / w;
    out->x = (x * inv * 0.5f + 0.5f) * VIEW_W;
    out->y = (0.5f - y * inv * 0.5f) * VIEW_H;
    out->z = inv; // bigger is nearer
    return 1;
}

static V3 world_point(const M4 *m, V3 p)
{
    return v3(m->m[0] * p.x + m->m[1] * p.y + m->m[2] * p.z + m->m[3],
              m->m[4] * p.x + m->m[5] * p.y + m->m[6] * p.z + m->m[7],
              m->m[8] * p.x + m->m[9] * p.y + m->m[10] * p.z + m->m[11]);
}

static void put(int x, int y, u32 rgb)
{
    if (x < 0 || x >= VIEW_W || y < 0 || y >= VIEW_H)
        return;
    u8 *dst = s_fb + ((size_t)y * VIEW_W + x) * 3;
    dst[0] = (u8)(rgb & 0xFF);
    dst[1] = (u8)((rgb >> 8) & 0xFF);
    dst[2] = (u8)((rgb >> 16) & 0xFF);
}

static void draw_line(V3 a, V3 b, u32 rgb)
{
    float dx = b.x - a.x, dy = b.y - a.y;
    int steps = (int)(fabsf(dx) > fabsf(dy) ? fabsf(dx) : fabsf(dy));
    if (steps <= 0)
        return;
    if (steps > 1500)
        steps = 1500;

    for (int i = 0; i <= steps; i++) {
        float t = (float)i / (float)steps;
        int x = (int)(a.x + dx * t + 0.5f);
        int y = (int)(a.y + dy * t + 0.5f);
        float z = a.z + (b.z - a.z) * t;
        if (x < 0 || x >= VIEW_W || y < 0 || y >= VIEW_H)
            continue;
        int o = y * VIEW_W + x;
        if (z <= s_zbuf[o])
            continue;
        s_zbuf[o] = z;
        put(x, y, rgb);
    }
}

static float edge(V3 a, V3 b, float px, float py)
{
    return (b.x - a.x) * (py - a.y) - (b.y - a.y) * (px - a.x);
}

static u32 shade(u32 rgb, float k)
{
    int r = (int)(((rgb >> 16) & 0xFF) * k);
    int g = (int)(((rgb >> 8) & 0xFF) * k);
    int b = (int)((rgb & 0xFF) * k);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    return ((u32)r << 16) | ((u32)g << 8) | (u32)b;
}

static void fill_tri(V3 a, V3 b, V3 c, u32 rgb)
{
    float area = edge(a, b, c.x, c.y);
    if (fabsf(area) < 0.01f)
        return;

    float minx = fminf(a.x, fminf(b.x, c.x));
    float maxx = fmaxf(a.x, fmaxf(b.x, c.x));
    float miny = fminf(a.y, fminf(b.y, c.y));
    float maxy = fmaxf(a.y, fmaxf(b.y, c.y));

    int x0 = (int)minx, x1 = (int)maxx + 1;
    int y0 = (int)miny, y1 = (int)maxy + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > VIEW_W) x1 = VIEW_W;
    if (y1 > VIEW_H) y1 = VIEW_H;

    float inv = 1.0f / area;
    for (int y = y0; y < y1; y++) {
        float py = (float)y + 0.5f;
        u8 *row = s_fb + (size_t)y * VIEW_W * 3;
        for (int x = x0; x < x1; x++) {
            float px = (float)x + 0.5f;
            float w0 = edge(b, c, px, py) * inv;
            float w1 = edge(c, a, px, py) * inv;
            float w2 = 1.0f - w0 - w1;
            if (w0 < 0 || w1 < 0 || w2 < 0)
                continue;
            float z = w0 * a.z + w1 * b.z + w2 * c.z;
            int o = y * VIEW_W + x;
            if (z <= s_zbuf[o])
                continue;
            s_zbuf[o] = z;
            u8 *dst = row + (size_t)x * 3;
            dst[0] = (u8)(rgb & 0xFF);
            dst[1] = (u8)((rgb >> 8) & 0xFF);
            dst[2] = (u8)((rgb >> 16) & 0xFF);
        }
    }
}

static void add_line(const M4 *mvp, V3 a, V3 b, u32 rgb)
{
    V3 pa, pb;
    if (!project(mvp, a, &pa) || !project(mvp, b, &pb))
        return;
    draw_line(pa, pb, rgb);
}

static void draw_grid(const M4 *mvp)
{
    for (int i = -8; i <= 8; i++) {
        u32 c = (i == 0) ? 0x30465E : 0x1D2835;
        add_line(mvp, v3((float)i, 0, -8), v3((float)i, 0, 8), c);
        add_line(mvp, v3(-8, 0, (float)i), v3(8, 0, (float)i), c);
    }
    add_line(mvp, v3(0, 0, 0), v3(3, 0, 0), 0x8C3B36);
    add_line(mvp, v3(0, 0, 0), v3(0, 0, 3), 0x3B5FA8);
}

static void draw_mesh(const Mesh *m, const M4 *model, const M4 *mvp, int wire, int colorIdx)
{
    V3 scr[MAX_V];
    unsigned char ok[MAX_V];

    for (int i = 0; i < m->nv; i++)
        ok[i] = (unsigned char)project(mvp, m->v[i], &scr[i]);

    u32 base = PALETTE[colorIdx & 7];

    for (int t = 0; t < m->ni; t += 3) {
        int a = m->idx[t], b = m->idx[t + 1], c = m->idx[t + 2];
        if (!ok[a] || !ok[b] || !ok[c])
            continue;

        V3 wa = world_point(model, m->v[a]);
        V3 wb = world_point(model, m->v[b]);
        V3 wc = world_point(model, m->v[c]);
        V3 n = v_norm(v_cross(v_sub(wb, wa), v_sub(wc, wa)));
        float d = fabsf(n.x * 0.42f + n.y * 0.78f + n.z * 0.46f);
        u32 rgb = shade(base, 0.42f + 0.58f * d);

        if (wire) {
            draw_line(scr[a], scr[b], rgb);
            draw_line(scr[b], scr[c], rgb);
            draw_line(scr[c], scr[a], rgb);
        } else {
            fill_tri(scr[a], scr[b], scr[c], rgb);
        }
    }
}

void render_init(void)
{
    for (int i = 0; i < SHAPE_COUNT; i++)
        mesh_build(i, &s_mesh[i]);
}

void render_top(const Scene *sc, float yaw, float pitch, float dist)
{
    u8 *screen = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, NULL, NULL);
    if (!screen)
        return;

    // Draw flat into our own picture, then copy it to the rotated screen.
    s_fb = s_canvas;
    gx_gradient(s_fb, VIEW_W, VIEW_H, 0x22303F, 0x0A0E13);
    for (int i = 0; i < VIEW_W * VIEW_H; i++)
        s_zbuf[i] = 0.0f;

    if (pitch > 1.35f) pitch = 1.35f;
    if (pitch < -0.25f) pitch = -0.25f;
    if (dist < 2.5f) dist = 2.5f;
    if (dist > 22.0f) dist = 22.0f;

    V3 target = v3(0, 0.5f, 0);
    float cp = cosf(pitch);
    V3 eye = v3(target.x + dist * cp * sinf(yaw), target.y + dist * sinf(pitch), target.z + dist * cp * cosf(yaw));

    M4 view = m_look(eye, target, v3(0, 1, 0));
    M4 proj = m_persp(1.0f, (float)VIEW_W / (float)VIEW_H, 0.1f, 200.0f);
    M4 vp = m_mul(proj, view);

    draw_grid(&vp);

    for (int i = 0; i < sc->count; i++) {
        const Object *o = &sc->obj[i];
        if (o->shape < 0 || o->shape >= SHAPE_COUNT)
            continue;
        M4 model = m_mul(m_trans(o->pos),
                         m_mul(m_roty(o->rot.y),
                               m_mul(m_rotx(o->rot.x),
                                     m_mul(m_rotz(o->rot.z), m_scale(o->scale)))));
        M4 mvp = m_mul(vp, model);
        draw_mesh(&s_mesh[o->shape], &model, &mvp, sc->wire, o->color);
    }

    gx_blit(screen, s_canvas, VIEW_W, VIEW_H);
}

void render_boot(void)
{
    static Scene boot;
    memset(&boot, 0, sizeof(boot));
    boot.count = 1;
    boot.obj[0].shape = OBJ_CUBE;
    boot.obj[0].pos = v3(0, 0.8f, 0);
    boot.obj[0].rot = v3(0.4f, 0.7f, 0);
    boot.obj[0].scale = v3(1, 1, 1);
    boot.obj[0].color = 0;
    render_top(&boot, 0.7f, 0.35f, 6.0f);
}
