#include "world/patrol.h"
#include "world/blocktype.h"

bool patrol_can_enter(const Level *level, int x, int y, int z)
{
    if (x < 0 || x >= level->width || y < 1 || y >= level->height || z < 0 || z >= level->depth) {
        return false;
    }
    return level->cells[y][x][z].type == BLOCK_EMPTY && BLOCK_INFO[level->cells[y - 1][x][z].type].walkable_on;
}
