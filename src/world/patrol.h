#ifndef PATROL_H
#define PATROL_H

#include <stdbool.h>
#include "world/level.h"

/* A Burr may stand in (x, y, z): an empty cell (plates are fine) above a walkable floor. */
bool patrol_can_enter(const Level *level, int x, int y, int z);

#endif
