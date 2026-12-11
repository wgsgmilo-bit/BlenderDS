#pragma once

#include "render.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const char *COLOR_NAMES[8];

void scene_reset(Scene *sc);

// 1 when the object was added, 0 when the scene is full.
int scene_add(Scene *sc);
void scene_delete(Scene *sc);
void scene_cycle_color(Scene *sc);
void scene_cycle_shape(Scene *sc);

// 1 on success.
int scene_save(const Scene *sc);
int scene_load(Scene *sc);

#ifdef __cplusplus
}
#endif
