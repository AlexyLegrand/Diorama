#ifndef PETAL_H
#define PETAL_H

#include "raylib.h"

void petal_load(void);

void petal_unload(void);

/* Duration of the pick-up pop, seconds. */
float petal_pop_duration(void);

/* cell: the grid cell it floats in; pop_age < 0 while still on the floor. */
void petal_draw(Vector3 cell, float spin_time, float pop_age);

#endif
