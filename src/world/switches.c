#include "world/switches.h"
#include <stddef.h>

static bool same(GridPos a, int x, int y, int z)
{
    return a.x == x && a.y == y && a.z == z;
}

static bool in_level(const Level *level, int x, int y, int z)
{
    return x >= 0 && x < level->width && y >= 0 && y < level->height && z >= 0 && z < level->depth;
}

static bool crate_at(const Level *level, int x, int y, int z)
{
    return in_level(level, x, y, z) && level->cells[y][x][z].type == BLOCK_CRATE;
}

static bool extra_at(const GridPos *extra, int count, int x, int y, int z)
{
    for (int i = 0; i < count; i++) {
        if (same(extra[i], x, y, z)) {
            return true;
        }
    }
    return false;
}

bool switches_plate_down(const Level *level, int plate, GridPos player, const GridPos *extra, int extra_count)
{
    GridPos p = level->plates[plate];

    (void)extra;
    (void)extra_count; /* Burrs do not press plates */
    return same(player, p.x, p.y, p.z) || crate_at(level, p.x, p.y, p.z);
}

bool switches_pressed(const Level *level, GridPos player)
{
    for (int i = 0; i < level->plate_count; i++) {
        if (switches_plate_down(level, i, player, NULL, 0)) {
            return true;
        }
    }
    return false;
}

bool switches_apply(Level *level, GridPos player, const GridPos *extra_occupied, int extra_count)
{
    bool pressed = switches_pressed(level, player);
    bool changed = false;

    for (int i = 0; i < level->toggle_count; i++) {
        GridPos t = level->toggles[i];
        Cell *cell = &level->cells[t.y][t.x][t.z];
        bool wants_solid = level->toggle_raised_at_start[i] != pressed;
        bool occupied = same(player, t.x, t.y, t.z) || extra_at(extra_occupied, extra_count, t.x, t.y, t.z);
        bool loaded = same(player, t.x, t.y + 1, t.z) || crate_at(level, t.x, t.y + 1, t.z)
                      || extra_at(extra_occupied, extra_count, t.x, t.y + 1, t.z);
        BlockType want;

        if (cell->type != BLOCK_TOGGLE && cell->type != BLOCK_EMPTY) {
            continue; /* a crate (or something else) sits in the cell: leave it */
        }
        want = (wants_solid ? !occupied : loaded) ? BLOCK_TOGGLE : BLOCK_EMPTY;
        if (cell->type != want) {
            cell->type = want;
            changed = true;
        }
    }
    return changed;
}
