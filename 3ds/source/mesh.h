#pragma once

#include <3ds.h>

#include "math3d.h"

#define MAX_V 260
#define MAX_I 1200

typedef struct {
    V3 v[MAX_V];
    int nv;
    u16 idx[MAX_I];
    int ni;
} Mesh;

// Fills m with one of the shapes: 0 cube, 1 sphere, 2 cone, 3 plane.
void mesh_build(int shape, Mesh *m);
