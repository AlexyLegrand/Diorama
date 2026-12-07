#ifndef DRESSING_H
#define DRESSING_H

#include "world/level.h"

void dressing_load(const char *world_dir);

void dressing_unload(void);

void dressing_draw(const Level *level);

#endif
