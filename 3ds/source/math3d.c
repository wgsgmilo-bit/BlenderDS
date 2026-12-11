#include "math3d.h"

#include <math.h>
#include <string.h>

V3 v3(float x, float y, float z)
{
    V3 r = { x, y, z };
    return r;
}

V3 v_sub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }

float v_dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

V3 v_cross(V3 a, V3 b)
{
    return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

V3 v_norm(V3 a)
{
    float l = sqrtf(v_dot(a, a));
    if (l < 1e-6f)
        return v3(0, 0, 0);
    return v3(a.x / l, a.y / l, a.z / l);
}

M4 m_id(void)
{
    M4 r;
    memset(&r, 0, sizeof(r));
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

M4 m_mul(M4 a, M4 b)
{
    M4 r;
    for (int row = 0; row < 4; row++)
        for (int col = 0; col < 4; col++) {
            float s = 0;
            for (int k = 0; k < 4; k++)
                s += a.m[row * 4 + k] * b.m[k * 4 + col];
            r.m[row * 4 + col] = s;
        }
    return r;
}

M4 m_trans(V3 p)
{
    M4 r = m_id();
    r.m[3] = p.x;
    r.m[7] = p.y;
    r.m[11] = p.z;
    return r;
}

M4 m_scale(V3 s)
{
    M4 r = m_id();
    r.m[0] = s.x;
    r.m[5] = s.y;
    r.m[10] = s.z;
    return r;
}

M4 m_rotx(float a)
{
    M4 r = m_id();
    float c = cosf(a), s = sinf(a);
    r.m[5] = c; r.m[6] = -s;
    r.m[9] = s; r.m[10] = c;
    return r;
}

M4 m_roty(float a)
{
    M4 r = m_id();
    float c = cosf(a), s = sinf(a);
    r.m[0] = c; r.m[2] = s;
    r.m[8] = -s; r.m[10] = c;
    return r;
}

M4 m_rotz(float a)
{
    M4 r = m_id();
    float c = cosf(a), s = sinf(a);
    r.m[0] = c; r.m[1] = -s;
    r.m[4] = s; r.m[5] = c;
    return r;
}

M4 m_persp(float fovy, float aspect, float zn, float zf)
{
    M4 r;
    memset(&r, 0, sizeof(r));
    float f = 1.0f / tanf(fovy * 0.5f);
    r.m[0] = f / aspect;
    r.m[5] = f;
    r.m[10] = (zf + zn) / (zn - zf);
    r.m[11] = 2.0f * zf * zn / (zn - zf);
    r.m[14] = -1.0f;
    return r;
}

M4 m_look(V3 eye, V3 center, V3 up)
{
    V3 f = v_norm(v_sub(center, eye));
    V3 s = v_norm(v_cross(f, up));
    V3 u = v_cross(s, f);
    M4 r = m_id();
    r.m[0] = s.x; r.m[1] = s.y; r.m[2] = s.z;  r.m[3] = -v_dot(s, eye);
    r.m[4] = u.x; r.m[5] = u.y; r.m[6] = u.z;  r.m[7] = -v_dot(u, eye);
    r.m[8] = -f.x; r.m[9] = -f.y; r.m[10] = -f.z; r.m[11] = v_dot(f, eye);
    return r;
}
