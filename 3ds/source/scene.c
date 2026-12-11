#include "scene.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "render.h"

const char *COLOR_NAMES[8] = { "ORANGE", "BLUE", "GREEN", "RED", "GREY", "WHITE", "PURPLE", "YELLOW" };

#define SAVE_DIR "sdmc:/3ds/BlenderDS"
#define SAVE_FILE SAVE_DIR "/scene.txt"

void scene_reset(Scene *sc)
{
    memset(sc, 0, sizeof(*sc));
    sc->count = 1;
    sc->selected = 0;
    sc->color = 0;
    sc->shape = OBJ_CUBE;
    sc->wire = 0;
    sc->obj[0].shape = OBJ_CUBE;
    sc->obj[0].pos = v3(0, 0.8f, 0);
    sc->obj[0].rot = v3(0.35f, 0.55f, 0);
    sc->obj[0].scale = v3(1, 1, 1);
    sc->obj[0].color = 1;
}

int scene_add(Scene *sc)
{
    if (sc->count >= MAX_OBJECTS)
        return 0;

    int i = sc->count++;
    Object *o = &sc->obj[i];
    memset(o, 0, sizeof(*o));
    o->shape = sc->shape;
    o->color = sc->color;
    o->scale = v3(1, 1, 1);
    o->rot = v3(0.2f, 0.6f, 0);

    float spread = 1.6f + 0.35f * (float)(i % 4);
    o->pos = v3(sinf((float)i * 2.1f) * spread, 0.8f, cosf((float)i * 2.1f) * spread);
    sc->selected = i;
    return 1;
}

void scene_delete(Scene *sc)
{
    if (sc->count == 0)
        return;
    int i = sc->selected;
    for (; i < sc->count - 1; i++)
        sc->obj[i] = sc->obj[i + 1];
    sc->count--;
    if (sc->selected >= sc->count)
        sc->selected = sc->count > 0 ? sc->count - 1 : 0;
}

void scene_cycle_shape(Scene *sc)
{
    sc->shape = (sc->shape + 1) % SHAPE_COUNT;
}

void scene_cycle_color(Scene *sc)
{
    sc->color = (sc->color + 1) % 8;
    if (sc->count > 0 && sc->selected < sc->count)
        sc->obj[sc->selected].color = sc->color;
}

int scene_save(const Scene *sc)
{
    FILE *f = fopen(SAVE_FILE, "w");
    if (!f)
        return 0;

    fprintf(f, "blenderds 1\n");
    fprintf(f, "%d %d %d %d\n", sc->count, sc->selected, sc->color, sc->shape);
    for (int i = 0; i < sc->count; i++) {
        const Object *o = &sc->obj[i];
        fprintf(f, "%d %d %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f\n",
                o->shape, o->color,
                o->pos.x, o->pos.y, o->pos.z,
                o->rot.x, o->rot.y, o->rot.z,
                o->scale.x, o->scale.y, o->scale.z);
    }
    fclose(f);
    return 1;
}

int scene_load(Scene *sc)
{
    FILE *f = fopen(SAVE_FILE, "r");
    if (!f)
        return 0;

    char magic[16];
    if (fscanf(f, "%15s", magic) != 1 || strcmp(magic, "blenderds") != 0) {
        fclose(f);
        return 0;
    }

    int version = 0, count = 0, selected = 0, color = 0, shape = 0;
    if (fscanf(f, "%d", &version) != 1 ||
        fscanf(f, "%d %d %d %d", &count, &selected, &color, &shape) != 4) {
        fclose(f);
        return 0;
    }

    if (count < 0)
        count = 0;
    if (count > MAX_OBJECTS)
        count = MAX_OBJECTS;

    Scene out;
    memset(&out, 0, sizeof(out));
    out.count = count;
    out.selected = (selected >= 0 && selected < count) ? selected : 0;
    out.color = (color >= 0 && color < 8) ? color : 0;
    out.shape = (shape >= 0 && shape < SHAPE_COUNT) ? shape : 0;

    for (int i = 0; i < count; i++) {
        Object *o = &out.obj[i];
        if (fscanf(f, "%d %d %f %f %f %f %f %f %f %f %f",
                   &o->shape, &o->color,
                   &o->pos.x, &o->pos.y, &o->pos.z,
                   &o->rot.x, &o->rot.y, &o->rot.z,
                   &o->scale.x, &o->scale.y, &o->scale.z) != 11) {
            out.count = i;
            break;
        }
        if (o->shape < 0 || o->shape >= SHAPE_COUNT)
            o->shape = OBJ_CUBE;
        if (o->color < 0 || o->color > 7)
            o->color = 0;
    }
    fclose(f);

    *sc = out;
    return 1;
}
