#pragma once

// Small vector and 4x4 matrix helpers for the software renderer.
// Matrices are row major: v' = M * v.

typedef struct {
    float x, y, z;
} V3;

typedef struct {
    float m[16];
} M4;

V3 v3(float x, float y, float z);
V3 v_sub(V3 a, V3 b);
float v_dot(V3 a, V3 b);
V3 v_cross(V3 a, V3 b);
V3 v_norm(V3 a);

M4 m_id(void);
M4 m_mul(M4 a, M4 b);
M4 m_trans(V3 p);
M4 m_scale(V3 s);
M4 m_rotx(float a);
M4 m_roty(float a);
M4 m_rotz(float a);
M4 m_persp(float fovy, float aspect, float zn, float zf);
M4 m_look(V3 eye, V3 center, V3 up);
