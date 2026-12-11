#pragma once

#include <3ds.h>

#include "math3d.h"

#ifdef __cplusplus
extern "C" {
#endif

#define VIEW_W 400
#define VIEW_H 240

#define OBJ_CUBE 0
#define OBJ_SPHERE 1
#define OBJ_CONE 2
#define OBJ_PLANE 3
#define SHAPE_COUNT 4

#define MAX_OBJECTS 24

typedef struct {
    int shape;
    V3 pos;
    V3 rot;     // radians
    V3 scale;
    int color;  // palette index
} Object;

typedef struct {
    Object obj[MAX_OBJECTS];
    int count;
    int selected;
    int color;  // colour for the next object
    int shape;  // shape for the next object
    int wire;   // 1 = wireframe
} Scene;

void render_init(void);

// Draws the scene on the top screen.
void render_top(const Scene *sc, float yaw, float pitch, float dist);

// Draws one cube, used as the first picture at startup.
void render_boot(void);

const char *render_shape_name(int shape);

#ifdef __cplusplus
}
#endif
