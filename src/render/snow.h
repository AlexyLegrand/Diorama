#ifndef SNOW_H
#define SNOW_H

#include "raylib.h"

#define SNOW_MAX 200

void snow_load(void);

void snow_unload(void);

/* count flakes (0 = off, clamped to SNOW_MAX) falling in a box around center; reseeds when count or center change. */
void snow_update(int count, Vector3 center, float dt);

void snow_draw(Camera3D camera);

#endif
