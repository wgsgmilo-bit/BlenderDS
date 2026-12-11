#include "mesh.h"

#include <math.h>

static void mesh_begin(Mesh *m)
{
    m->nv = 0;
    m->ni = 0;
}

static int mesh_add(Mesh *m, float x, float y, float z)
{
    if (m->nv >= MAX_V)
        return 0;
    m->v[m->nv] = v3(x, y, z);
    return m->nv++;
}

static void mesh_tri(Mesh *m, int a, int b, int c)
{
    if (m->ni + 3 > MAX_I)
        return;
    m->idx[m->ni++] = (u16)a;
    m->idx[m->ni++] = (u16)b;
    m->idx[m->ni++] = (u16)c;
}

static void build_cube(Mesh *m)
{
    mesh_begin(m);
    mesh_add(m, -1, -1, -1); // 0
    mesh_add(m,  1, -1, -1); // 1
    mesh_add(m,  1,  1, -1); // 2
    mesh_add(m, -1,  1, -1); // 3
    mesh_add(m, -1, -1,  1); // 4
    mesh_add(m,  1, -1,  1); // 5
    mesh_add(m,  1,  1,  1); // 6
    mesh_add(m, -1,  1,  1); // 7

    mesh_tri(m, 4, 5, 6); mesh_tri(m, 4, 6, 7); // front
    mesh_tri(m, 1, 0, 3); mesh_tri(m, 1, 3, 2); // back
    mesh_tri(m, 0, 4, 7); mesh_tri(m, 0, 7, 3); // left
    mesh_tri(m, 5, 1, 2); mesh_tri(m, 5, 2, 6); // right
    mesh_tri(m, 7, 6, 2); mesh_tri(m, 7, 2, 3); // top
    mesh_tri(m, 0, 1, 5); mesh_tri(m, 0, 5, 4); // bottom
}

static void build_plane(Mesh *m)
{
    mesh_begin(m);
    mesh_add(m, -1.5f, 0, -1.5f);
    mesh_add(m,  1.5f, 0, -1.5f);
    mesh_add(m,  1.5f, 0,  1.5f);
    mesh_add(m, -1.5f, 0,  1.5f);
    mesh_tri(m, 0, 1, 2);
    mesh_tri(m, 0, 2, 3);
}

static void build_sphere(Mesh *m)
{
    const int slices = 14;
    const int stacks = 10;
    mesh_begin(m);

    for (int i = 0; i <= stacks; i++) {
        float phi = (float)M_PI * i / stacks;
        float y = cosf(phi);
        float r = sinf(phi);
        for (int j = 0; j <= slices; j++) {
            float th = 2.0f * (float)M_PI * j / slices;
            mesh_add(m, r * cosf(th), y, r * sinf(th));
        }
    }

    for (int i = 0; i < stacks; i++) {
        for (int j = 0; j < slices; j++) {
            int a = i * (slices + 1) + j;
            int b = a + slices + 1;
            mesh_tri(m, a, b, a + 1);
            mesh_tri(m, a + 1, b, b + 1);
        }
    }
}

static void build_cone(Mesh *m)
{
    const int seg = 16;
    mesh_begin(m);

    int apex = mesh_add(m, 0, 1, 0);
    int base = m->nv;
    for (int i = 0; i < seg; i++) {
        float th = 2.0f * (float)M_PI * i / seg;
        mesh_add(m, cosf(th), -1, sinf(th));
    }
    int centre = mesh_add(m, 0, -1, 0);

    for (int i = 0; i < seg; i++) {
        int a = base + i;
        int b = base + (i + 1) % seg;
        mesh_tri(m, apex, a, b);
        mesh_tri(m, centre, b, a);
    }
}

void mesh_build(int shape, Mesh *m)
{
    switch (shape) {
    case 1: build_sphere(m); break;
    case 2: build_cone(m); break;
    case 3: build_plane(m); break;
    default: build_cube(m); break;
    }
}
