#include <3ds.h>
#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "render.h"
#include "scene.h"

#define UI_W 320
#define UI_H 240

enum { ACT_ADD, ACT_DEL, ACT_SHAPE, ACT_COLOR, ACT_WIRE, ACT_RESET, ACT_SAVE, ACT_LOAD, ACT_VIEW };

typedef struct {
    int x0, y0, x1, y1;
    const char *label;
    int action;
} Button;

static Scene s_scene;
static u8 s_ui[UI_W * UI_H * 3];
static float s_yaw = 0.75f, s_pitch = 0.36f, s_dist = 7.2f;
static char s_msg[40];
static u64 s_msgTime;
static Button s_btn[9];

static void say(const char *text)
{
    snprintf(s_msg, sizeof(s_msg), "%s", text);
    s_msgTime = osGetTime();
}

static void do_action(int action)
{
    switch (action) {
    case ACT_ADD:
        say(scene_add(&s_scene) ? "OBJECT ADDED" : "SCENE IS FULL");
        break;
    case ACT_DEL:
        scene_delete(&s_scene);
        say("OBJECT DELETED");
        break;
    case ACT_SHAPE:
        scene_cycle_shape(&s_scene);
        say(render_shape_name(s_scene.shape));
        break;
    case ACT_COLOR:
        scene_cycle_color(&s_scene);
        say(COLOR_NAMES[s_scene.color & 7]);
        break;
    case ACT_WIRE:
        s_scene.wire = !s_scene.wire;
        say(s_scene.wire ? "WIREFRAME" : "SOLID");
        break;
    case ACT_RESET:
        scene_reset(&s_scene);
        say("SCENE RESET");
        break;
    case ACT_SAVE:
        say(scene_save(&s_scene) ? "SCENE SAVED" : "CANNOT WRITE SD");
        break;
    case ACT_LOAD:
        say(scene_load(&s_scene) ? "SCENE LOADED" : "NO SAVED SCENE");
        break;
    case ACT_VIEW:
        s_yaw = 0.75f;
        s_pitch = 0.36f;
        s_dist = 7.2f;
        break;
    }
}

static void ui_buttons(void)
{
    const char *labels[9] = { "ADD", "DELETE", "SHAPE", "COLOR", "WIRE", "RESET", "SAVE", "LOAD", "VIEW" };
    const int actions[9] = { ACT_ADD, ACT_DEL, ACT_SHAPE, ACT_COLOR, ACT_WIRE, ACT_RESET, ACT_SAVE, ACT_LOAD, ACT_VIEW };
    const int bw = 100, bh = 32, gap = 4;
    const int x0 = 5, y0 = 124;

    for (int i = 0; i < 9; i++) {
        int row = i / 3, col = i % 3;
        s_btn[i].x0 = x0 + col * (bw + gap);
        s_btn[i].y0 = y0 + row * (bh + gap);
        s_btn[i].x1 = s_btn[i].x0 + bw;
        s_btn[i].y1 = s_btn[i].y0 + bh;
        s_btn[i].label = labels[i];
        s_btn[i].action = actions[i];
    }
}

static void ui_touch(int px, int py)
{
    for (int i = 0; i < 9; i++) {
        if (px >= s_btn[i].x0 && px < s_btn[i].x1 && py >= s_btn[i].y0 && py < s_btn[i].y1) {
            do_action(s_btn[i].action);
            return;
        }
    }
}

static void ui_draw(void)
{
    u8 *screen = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, NULL, NULL);
    if (!screen)
        return;

    // Draw flat into our own picture, then copy it to the rotated screen.
    u8 *fb = s_ui;

    gx_fill(fb, UI_W, UI_H, 0, 0, UI_W, UI_H, 0x14171C);
    gx_fill(fb, UI_W, UI_H, 0, 0, UI_W, 32, 0x1E232A);
    gx_fill(fb, UI_W, UI_H, 0, 32, UI_W, 34, 0xF28620);

    // Blender style mark: a ring with a dot.
    gx_fill(fb, UI_W, UI_H, 10, 8, 26, 24, 0xF28620);
    gx_fill(fb, UI_W, UI_H, 14, 12, 22, 20, 0x1E232A);
    gx_fill(fb, UI_W, UI_H, 16, 14, 20, 18, 0xF28620);

    gx_text(fb, UI_W, UI_H, 34, 9, "BLENDER DS", 2, 0xF2F4F8);
    gx_text(fb, UI_W, UI_H, 286, 12, "1.1", 1, 0x7D8794);

    char line[48];
    snprintf(line, sizeof(line), "OBJECTS %d", s_scene.count);
    gx_text(fb, UI_W, UI_H, 8, 42, line, 1, 0x9AA4B2);

    snprintf(line, sizeof(line), "SHAPE %s", render_shape_name(s_scene.shape));
    gx_text(fb, UI_W, UI_H, 8, 54, line, 1, 0x9AA4B2);

    snprintf(line, sizeof(line), "COLOR %s", COLOR_NAMES[s_scene.color & 7]);
    gx_text(fb, UI_W, UI_H, 8, 66, line, 1, 0x9AA4B2);

    if (s_scene.count > 0) {
        const Object *o = &s_scene.obj[s_scene.selected];
        snprintf(line, sizeof(line), "SELECTED %d  %s  %s", s_scene.selected + 1,
                 render_shape_name(o->shape), COLOR_NAMES[o->color & 7]);
        gx_text(fb, UI_W, UI_H, 8, 84, line, 1, 0xF28620);

        snprintf(line, sizeof(line), "POS %.1f %.1f %.1f  SCALE %.1f", o->pos.x, o->pos.y, o->pos.z, o->scale.x);
        gx_text(fb, UI_W, UI_H, 8, 96, line, 1, 0x8A93A0);

        snprintf(line, sizeof(line), "ROT Y %.0f  %s", o->rot.y * 57.3f, s_scene.wire ? "WIRE" : "SOLID");
        gx_text(fb, UI_W, UI_H, 8, 108, line, 1, 0x8A93A0);
    } else {
        gx_text(fb, UI_W, UI_H, 8, 84, "EMPTY SCENE  TAP ADD", 1, 0xF28620);
    }

    for (int i = 0; i < 9; i++) {
        u32 fill = 0x262C35;
        if (s_btn[i].action == ACT_ADD)
            fill = 0x8A4A12;
        if (s_btn[i].action == ACT_SAVE || s_btn[i].action == ACT_LOAD)
            fill = 0x1F3A52;
        gx_fill(fb, UI_W, UI_H, s_btn[i].x0, s_btn[i].y0, s_btn[i].x1, s_btn[i].y1, fill);
        gx_fill(fb, UI_W, UI_H, s_btn[i].x0, s_btn[i].y0, s_btn[i].x1, s_btn[i].y0 + 1, 0x3A4250);
        int tw = gx_text_w(s_btn[i].label, 2);
        gx_text(fb, UI_W, UI_H, s_btn[i].x0 + (100 - tw) / 2, s_btn[i].y0 + 9, s_btn[i].label, 2, 0xF2F4F8);
    }

    if (s_msg[0] && osGetTime() - s_msgTime < 1400)
        gx_text(fb, UI_W, UI_H, 8, 230, s_msg, 1, 0xF28620);
    else
        gx_text(fb, UI_W, UI_H, 8, 230, "PAD ORBIT  DPAD MOVE  L/R ZOOM", 1, 0x6E7885);

    gx_blit(screen, s_ui, UI_W, UI_H);
}

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    gfxInitDefault();
    gfxSetDoubleBuffering(GFX_TOP, false);
    gfxSetDoubleBuffering(GFX_BOTTOM, false);

    render_init();
    scene_reset(&s_scene);
    ui_buttons();
    render_boot();
    ui_draw();
    gfxFlushBuffers();
    gfxSwapBuffers();

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();

        if (down & KEY_START)
            break;
        if (down & KEY_SELECT)
            do_action(ACT_WIRE);
        if (down & KEY_A)
            do_action(ACT_ADD);
        if (down & KEY_B)
            do_action(ACT_DEL);
        if (down & KEY_X)
            do_action(ACT_COLOR);
        if (down & KEY_Y)
            do_action(ACT_SHAPE);

        touchPosition touch;
        hidTouchRead(&touch);
        if (down & KEY_TOUCH)
            ui_touch(touch.px, touch.py);

        circlePosition circle;
        hidCircleRead(&circle);
        s_yaw += (float)circle.dx / 156.0f * 0.055f;
        s_pitch += (float)circle.dy / 156.0f * 0.045f;

        u32 held = hidKeysHeld();
        if (s_scene.count > 0) {
            Object *o = &s_scene.obj[s_scene.selected];
            if (held & KEY_DUP) o->pos.y += 0.04f;
            if (held & KEY_DDOWN) o->pos.y -= 0.04f;
            if (held & KEY_DLEFT) o->pos.x -= 0.04f;
            if (held & KEY_DRIGHT) o->pos.x += 0.04f;
        }
        if (held & KEY_L) s_dist += 0.12f;
        if (held & KEY_R) s_dist -= 0.12f;

        render_top(&s_scene, s_yaw, s_pitch, s_dist);
        ui_draw();

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    gfxExit();
    return 0;
}
