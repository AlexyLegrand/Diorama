#ifndef SHADOW_H
#define SHADOW_H

#include <stdbool.h>
#include "raylib.h"

void shadow_load(void);

void shadow_unload(void);

void shadow_begin(Vector3 center, float radius);

void shadow_end(void);

void shadow_apply(void);

#endif
