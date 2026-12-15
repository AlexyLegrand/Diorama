#include <math.h>
#include "entities/burr.h"
#include "world/patrol.h"

static const int DIR_DX[4] = { [DIR_NORTH] = 0, [DIR_EAST] = 1, [DIR_SOUTH] = 0, [DIR_WEST] = -1 };
static const int DIR_DZ[4] = { [DIR_NORTH] = -1, [DIR_EAST] = 0, [DIR_SOUTH] = 1, [DIR_WEST] = 0 };

static Burr burrs[LEVEL_MAX_ENEMIES];
static int burr_count;

static bool same(GridPos a, GridPos b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

static GridPos ahead(const Burr *b, Direction dir)
{
    return (GridPos){ b->cell.x + DIR_DX[dir], b->cell.y, b->cell.z + DIR_DZ[dir] };
}

/* Another Burr stands in or heads to the cell. */
static bool claimed(int self, GridPos cell)
{
    for (int i = 0; i < burr_count; i++) {
        if (i != self && burrs[i].alive && (same(burrs[i].cell, cell) || (burrs[i].moving && same(burrs[i].target, cell)))) {
            return true;
        }
    }
    return false;
}

static bool can_go(const Level *level, int self, GridPos cell)
{
    return patrol_can_enter(level, cell.x, cell.y, cell.z) && !claimed(self, cell);
}

static Direction opposite(Direction dir)
{
    return (Direction)((dir + 2) % 4);
}

void burrs_reset(const Level *level)
{
    burr_count = level->enemy_count;
    for (int i = 0; i < burr_count; i++) {
        burrs[i] = (Burr){ .cell = level->enemies[i], .target = level->enemies[i], .dir = level->enemy_dirs[i], .alive = true,
                           .phase = (float)i * 1.7f };
    }
}

/* Reverses direction; mid-step it walks back to the cell it left. */
static void reverse(Burr *b, float pause)
{
    if (b->moving) {
        GridPos from = b->cell;
        b->cell = b->target;
        b->target = from;
        b->progress = 1.0f - b->progress;
    }
    b->dir = opposite(b->dir);
    b->pause = pause;
    b->turn_spin = 1.0f;
}

static int step(const Level *level, int i, float dt)
{
    Burr *b = &burrs[i];
    int events = 0;

    b->phase += dt;
    b->turn_spin = fmaxf(0.0f, b->turn_spin - dt / BURR_TURN_PAUSE);
    if (b->moving) {
        b->progress += BURR_SPEED * dt;
        if (b->progress < 1.0f) {
            return 0;
        }
        b->cell = b->target;
        b->moving = false;
        b->progress = 0.0f;
    }
    if (b->pause > 0.0f) {
        b->pause -= dt;
        return 0;
    }
    GridPos next = ahead(b, b->dir);
    if (can_go(level, i, next)) {
        b->target = next;
        b->moving = true;
        b->progress = 0.0f;
        return 0;
    }
    if (can_go(level, i, ahead(b, opposite(b->dir)))) {
        reverse(b, BURR_TURN_PAUSE);
        events |= BURR_EVENT_TURN;
    } else {
        b->pause = BURR_TURN_PAUSE; /* boxed in: idle */
    }
    return events;
}

int burrs_update(const Level *level, float dt, bool crate_falling)
{
    int events = 0;

    for (int i = 0; i < burr_count; i++) {
        Burr *b = &burrs[i];
        if (!b->alive) {
            b->poof += dt;
            continue;
        }
        bool crushed = level->cells[b->cell.y][b->cell.x][b->cell.z].type != BLOCK_EMPTY
                       || (b->moving && level->cells[b->target.y][b->target.x][b->target.z].type != BLOCK_EMPTY);
        if (crushed && !crate_falling) { /* a crate fell on it */
            b->alive = false;
            b->poof = 0.0f;
            events |= BURR_EVENT_POOF;
            continue;
        }
        events |= step(level, i, dt);
    }
    return events;
}

const Burr *burrs_list(int *count)
{
    *count = burr_count;
    return burrs;
}

Vector3 burr_position(const Burr *burr)
{
    Vector3 from = { (float)burr->cell.x, (float)burr->cell.y, (float)burr->cell.z };

    if (!burr->moving) {
        return from;
    }
    Vector3 to = { (float)burr->target.x, (float)burr->target.y, (float)burr->target.z };
    return (Vector3){ from.x + (to.x - from.x) * burr->progress, from.y, from.z + (to.z - from.z) * burr->progress };
}

int burrs_cells(GridPos *out, int max)
{
    int n = 0;

    for (int i = 0; i < burr_count; i++) {
        if (!burrs[i].alive) {
            continue;
        }
        if (n < max) {
            out[n++] = burrs[i].cell;
        }
        if (burrs[i].moving && n < max) {
            out[n++] = burrs[i].target;
        }
    }
    return n;
}

bool burrs_hit(Vector3 player_pos)
{
    for (int i = 0; i < burr_count; i++) {
        Vector3 p = burr_position(&burrs[i]);
        float dx = p.x - player_pos.x;
        float dz = p.z - player_pos.z;
        if (burrs[i].alive && fabsf(p.y - player_pos.y) < 0.5f && sqrtf(dx * dx + dz * dz) < BURR_HIT_RADIUS) {
            return true;
        }
    }
    return false;
}

void burrs_turn_from(Vector3 player_pos)
{
    for (int i = 0; i < burr_count; i++) {
        Vector3 p = burr_position(&burrs[i]);
        float dx = p.x - player_pos.x;
        float dz = p.z - player_pos.z;
        if (burrs[i].alive && fabsf(p.y - player_pos.y) < 0.5f && sqrtf(dx * dx + dz * dz) < BURR_HIT_RADIUS) {
            reverse(&burrs[i], BURR_HIT_PAUSE);
        }
    }
}

bool burrs_crush_at(GridPos cell)
{
    for (int i = 0; i < burr_count; i++) {
        if (burrs[i].alive && same(burrs[i].cell, cell)) {
            burrs[i].alive = false;
            burrs[i].poof = 0.0f;
            return true;
        }
    }
    return false;
}

bool burrs_in_cell(GridPos cell)
{
    for (int i = 0; i < burr_count; i++) {
        if (burrs[i].alive && (same(burrs[i].cell, cell) || (burrs[i].moving && same(burrs[i].target, cell)))) {
            return true;
        }
    }
    return false;
}
