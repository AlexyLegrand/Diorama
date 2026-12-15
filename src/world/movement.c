#include "world/movement.h"
#include <assert.h>
#include <math.h>

static const int DIR_DX[4] = {
    [DIR_NORTH] = 0,
    [DIR_EAST]  = 1,
    [DIR_SOUTH] = 0,
    [DIR_WEST]  = -1,
};

static const int DIR_DZ[4] = {
    [DIR_NORTH] = -1,
    [DIR_EAST]  = 0,
    [DIR_SOUTH] = 1,
    [DIR_WEST]  = 0,
};

static Direction opposite(Direction dir)
{
    return (dir + 2) % 4;
}

static bool in_bounds(const Level *level, int x, int y, int z)
{
    bool x_ok = x >= 0 && x < level->width;
    bool y_ok = y >= 0 && y < level->height;
    bool z_ok = z >= 0 && z < level->depth;

    return x_ok && y_ok && z_ok;
}

static bool is_passable(const Level *level, int x, int y, int z)
{
    if (!in_bounds(level, x, y, z)) {
        return false;
    }
    BlockType type = level->cells[y][x][z].type;
    return type == BLOCK_EMPTY || type == BLOCK_STAR || type == BLOCK_LADDER;
}

static bool can_stand(const Level *level, int x, int y, int z)
{
    if (!is_passable(level, x, y, z) || y == 0) {
        return false;
    }
    BlockType below = level->cells[y - 1][x][z].type;
    return BLOCK_INFO[below].walkable_on;
}

bool movement_can_stand(const Level *level, int x, int y, int z)
{
    return can_stand(level, x, y, z);
}

static bool is_cell(const Level *level, int x, int y, int z, BlockType type, Direction dir)
{
    if (!in_bounds(level, x, y, z)) {
        return false;
    }
    Cell cell = level->cells[y][x][z];
    return cell.type == type && cell.dir == dir;
}

static void path_add(MovePath *path, float x, float y, float z, bool climbing, Direction facing)
{
    PathPoint *point = &path->points[path->count];

    point->position.x = x;
    point->position.y = y;
    point->position.z = z;
    point->climbing = climbing;
    point->facing = facing;
    path->count++;
}

static void path_end(MovePath *path, int x, int y, int z)
{
    path->end_x = x;
    path->end_y = y;
    path->end_z = z;
}

static bool plan_ladder_up(const Level *level, int x, int y, int z, Direction dir, MovePath *path)
{
    int dx = DIR_DX[dir];
    int dz = DIR_DZ[dir];
    int top = y;

    if (!is_cell(level, x, y, z, BLOCK_LADDER, dir)) {
        return false;
    }
    while (is_cell(level, x, top + 1, z, BLOCK_LADDER, dir)) {
        top++;
    }
    int exit_y = top + 1;
    if (!is_passable(level, x, exit_y, z) || !can_stand(level, x + dx, exit_y, z + dz)) {
        return false;
    }
    path_add(path, x, exit_y, z, true, dir);
    path_add(path, x + dx, exit_y, z + dz, false, dir);
    path_end(path, x + dx, exit_y, z + dz);
    return true;
}

static bool plan_stairs_up(const Level *level, int x, int y, int z, Direction dir, MovePath *path)
{
    int dx = DIR_DX[dir];
    int dz = DIR_DZ[dir];
    int end_x = x + 2 * dx;
    int end_z = z + 2 * dz;

    if (!is_cell(level, x + dx, y, z + dz, BLOCK_STAIRS, dir) || !can_stand(level, end_x, y + 1, end_z)) {
        return false;
    }
    path_add(path, x + 0.5f * dx, y, z + 0.5f * dz, false, dir);
    path_add(path, x + 1.5f * dx, y + 1, z + 1.5f * dz, false, dir);
    path_add(path, end_x, y + 1, end_z, false, dir);
    path_end(path, end_x, y + 1, end_z);
    return true;
}

static bool on_ice(const Level *level, int x, int y, int z)
{
    return y > 0 && level->cells[y - 1][x][z].type == BLOCK_ICE;
}

static bool plan_flat(const Level *level, int x, int y, int z, Direction dir, MovePath *path)
{
    int end_x = x + DIR_DX[dir];
    int end_z = z + DIR_DZ[dir];

    if (!can_stand(level, end_x, y, end_z)) {
        return false;
    }
    while (on_ice(level, end_x, y, end_z) && level->cells[y][end_x][end_z].type != BLOCK_STAR
           && can_stand(level, end_x + DIR_DX[dir], y, end_z + DIR_DZ[dir])) {
        end_x += DIR_DX[dir];
        end_z += DIR_DZ[dir];
        path->slide = true;
    }
    path_add(path, end_x, y, end_z, false, dir);
    path_end(path, end_x, y, end_z);
    return true;
}

static bool plan_stairs_down(const Level *level, int x, int y, int z, Direction dir, MovePath *path)
{
    int dx = DIR_DX[dir];
    int dz = DIR_DZ[dir];
    int end_x = x + 2 * dx;
    int end_z = z + 2 * dz;
    bool front_is_free = is_passable(level, x + dx, y, z + dz);
    bool stairs_below = is_cell(level, x + dx, y - 1, z + dz, BLOCK_STAIRS, opposite(dir));

    if (!front_is_free || !stairs_below || !can_stand(level, end_x, y - 1, end_z)) {
        return false;
    }
    path_add(path, x + 0.5f * dx, y, z + 0.5f * dz, false, dir);
    path_add(path, x + 1.5f * dx, y - 1, z + 1.5f * dz, false, dir);
    path_add(path, end_x, y - 1, end_z, false, dir);
    path_end(path, end_x, y - 1, end_z);
    return true;
}

static bool plan_ladder_down(const Level *level, int x, int y, int z, Direction dir, MovePath *path)
{
    int next_x = x + DIR_DX[dir];
    int next_z = z + DIR_DZ[dir];
    Direction wall_side = opposite(dir);
    int bottom = y - 1;

    if (!is_passable(level, next_x, y, next_z)) {
        return false;
    }
    if (!is_cell(level, next_x, bottom, next_z, BLOCK_LADDER, wall_side)) {
        return false;
    }
    while (is_cell(level, next_x, bottom - 1, next_z, BLOCK_LADDER, wall_side)) {
        bottom--;
    }
    if (!can_stand(level, next_x, bottom, next_z)) {
        return false;
    }
    path_add(path, next_x, y, next_z, false, dir);
    path_add(path, next_x, bottom, next_z, true, wall_side);
    path_end(path, next_x, bottom, next_z);
    return true;
}

/* Crate on ice keeps going until blocked or off the ice; over a gap it falls (rules 5-6). */
static void slide_crate(const Level *level, MovePath *path, Direction dir)
{
    GridPos cur = path->crate_side;

    while (on_ice(level, cur.x, cur.y, cur.z)) {
        int nx = cur.x + DIR_DX[dir];
        int nz = cur.z + DIR_DZ[dir];
        if (!in_bounds(level, nx, cur.y, nz) || level->cells[cur.y][nx][nz].type != BLOCK_EMPTY || level->crate_blocked[cur.y][nx][nz]) {
            break;
        }
        cur = (GridPos){ nx, cur.y, nz };
        path->crate_side = cur;
        path->crate_to = cur;
        if (level->cells[cur.y - 1][nx][nz].type == BLOCK_EMPTY) {
            int landing_y = cur.y;
            while (landing_y > 0 && level->cells[landing_y - 1][nx][nz].type == BLOCK_EMPTY) {
                landing_y--;
            }
            path->crate_to.y = landing_y;
            return;
        }
    }
}

static bool plan_push(const Level *level, int x, int y, int z, Direction dir, MovePath *path)
{
    int crate_x = x + DIR_DX[dir];
    int crate_z = z + DIR_DZ[dir];
    int side_x = crate_x + DIR_DX[dir];
    int side_z = crate_z + DIR_DZ[dir];

    if (!is_cell(level, crate_x, y, crate_z, BLOCK_CRATE, DIR_NORTH)) {
        return false;
    }
    if (!in_bounds(level, side_x, y, side_z) || level->cells[y][side_x][side_z].type != BLOCK_EMPTY || level->crate_blocked[y][side_x][side_z]) {
        return false;
    }
    int landing_y = y;
    while (landing_y > 0 && level->cells[landing_y - 1][side_x][side_z].type == BLOCK_EMPTY) {
        landing_y--;
    }
    bool player_floor_ok = y > 0 && BLOCK_INFO[level->cells[y - 1][crate_x][crate_z].type].walkable_on;
    if (!player_floor_ok) {
        return false;
    }
    path_add(path, crate_x, y, crate_z, false, dir);
    path_end(path, crate_x, y, crate_z);
    path->push = true;
    path->crate_from = (GridPos){ crate_x, y, crate_z };
    path->crate_side = (GridPos){ side_x, y, side_z };
    path->crate_to = (GridPos){ side_x, landing_y, side_z };
    if (landing_y == y) {
        slide_crate(level, path, dir);
    }
    return true;
}

bool movement_facing_crank(const Level *level, int x, int y, int z, Direction dir)
{
    int cx = x + DIR_DX[dir];
    int cz = z + DIR_DZ[dir];

    return is_cell(level, cx, y, cz, BLOCK_CRANK, opposite(dir));
}

void movement_apply(Level *level, const MovePath *path)
{
    if (!path->push) {
        return;
    }
    GridPos from = path->crate_from;
    GridPos to = path->crate_to;
    level->cells[to.y][to.x][to.z] = level->cells[from.y][from.x][from.z];
    level->cells[from.y][from.x][from.z] = (Cell){ BLOCK_EMPTY, DIR_NORTH };
}

bool movement_plan(const Level *level, int x, int y, int z, Direction dir, MovePath *path)
{
    path->count = 0;
    path->push = false;
    path->slide = false;
    if (plan_push(level, x, y, z, dir, path)) {
        return true;
    }
    if (plan_ladder_up(level, x, y, z, dir, path)) {
        return true;
    }
    if (plan_stairs_up(level, x, y, z, dir, path)) {
        return true;
    }
    if (plan_flat(level, x, y, z, dir, path)) {
        return true;
    }
    if (plan_stairs_down(level, x, y, z, dir, path)) {
        return true;
    }
    return plan_ladder_down(level, x, y, z, dir, path);
}

Direction movement_input_direction(float camera_yaw, int input_x, int input_y)
{
    const float tie_bias = 0.01f;
    float forward_x = -cosf(camera_yaw);
    float forward_z = -sinf(camera_yaw);
    float right_x = sinf(camera_yaw);
    float right_z = -cosf(camera_yaw);
    float move_x = forward_x * input_y + right_x * input_x;
    float move_z = forward_z * input_y + right_z * input_x;
    float angle = atan2f(move_z, move_x) + tie_bias;
    int quarter = (int)floorf(angle / (PI / 2.0f) + 0.5f);
    int index = ((quarter % 4) + 4) % 4;

    static const Direction QUARTER_TO_DIR[4] = { DIR_EAST, DIR_SOUTH, DIR_WEST, DIR_NORTH };
    return QUARTER_TO_DIR[index];
}

#define WALK_EPS 1e-4f

static int cell_of(float coord)
{
    return (int)floorf(coord + 0.5f);
}

/* Footprint radius against a cell Sprout cannot stand in: a solid wall or a drop. */
static float blocker_radius(const Level *level, int x, int y, int z)
{
    bool wall = in_bounds(level, x, y, z) && !is_passable(level, x, y, z);

    return wall ? WALK_WALL_RADIUS : WALK_EDGE_RADIUS;
}

/* Moves axis a (0 = x, 1 = z) of c by delta, then pulls it back to the face of every blocking cell it overlaps. */
static bool move_axis(const Level *level, int y, float c[2], int a, float delta)
{
    int o = 1 - a;
    float target = c[a] + delta;
    bool blocked = false;

    if (delta == 0.0f) {
        return false;
    }
    for (int i = cell_of(target - WALK_WALL_RADIUS); i <= cell_of(target + WALK_WALL_RADIUS); i++) {
        for (int j = cell_of(c[o] - WALK_WALL_RADIUS); j <= cell_of(c[o] + WALK_WALL_RADIUS); j++) {
            int cell[2];
            cell[a] = i;
            cell[o] = j;
            if (can_stand(level, cell[0], y, cell[1]) || ((delta > 0.0f) ? (float)i <= c[a] : (float)i >= c[a])) {
                continue;
            }
            float r = blocker_radius(level, cell[0], y, cell[1]);
            if (fabsf(c[o] - (float)j) >= 0.5f + r - WALK_EPS || fabsf(target - (float)i) >= 0.5f + r - WALK_EPS) {
                continue;
            }
            target = (delta > 0.0f) ? (float)i - 0.5f - r : (float)i + 0.5f + r;
            blocked = true;
        }
    }
    c[a] = target;
    return blocked;
}

/* A blocked step whose straight-ahead cell is free hit a diagonal corner: slide toward the lane and retry. */
static bool walk_axis(const Level *level, int y, float c[2], int a, float delta)
{
    float before[2] = { c[0], c[1] };
    int o = 1 - a;

    if (!move_axis(level, y, c, a, delta)) {
        return false;
    }
    int ahead[2] = { cell_of(before[0]), cell_of(before[1]) };
    float gap = (float)ahead[o] - before[o];
    ahead[a] += (delta > 0.0f) ? 1 : -1;
    if (!can_stand(level, ahead[0], y, ahead[1]) || gap == 0.0f) {
        return true;
    }
    c[0] = before[0];
    c[1] = before[1];
    c[o] += copysignf(fminf(fabsf(delta), fabsf(gap)), gap);
    move_axis(level, y, c, a, delta);
    return false;
}

WalkResult movement_walk(const Level *level, int y, Vector3 *position, float dx, float dz)
{
    WalkResult result = {0};
    float c[2] = { position->x, position->z };
    float delta[2] = { dx, dz };
    static const Direction DIRS[2][2] = { { DIR_WEST, DIR_EAST }, { DIR_NORTH, DIR_SOUTH } };

    bool was_free = can_stand(level, cell_of(c[0]), y, cell_of(c[1]));

    assert(fabsf(dx) <= WALK_MAX_STEP && fabsf(dz) <= WALK_MAX_STEP);
    for (int a = 0; a < 2; a++) {
        GridPos before = { cell_of(c[0]), y, cell_of(c[1]) };
        Direction dir = DIRS[a][delta[a] > 0.0f];
        if (walk_axis(level, y, c, a, delta[a])) {
            result.blocked[dir] = true;
        }
        GridPos after = { cell_of(c[0]), y, cell_of(c[1]) };
        if ((after.x != before.x || after.z != before.z) && on_ice(level, after.x, y, after.z)) {
            result.crossed_ice = true;
            result.from = before;
            result.cross_dir = dir;
            break;
        }
    }
    position->x = c[0];
    position->z = c[1];
    assert(!was_free || can_stand(level, cell_of(c[0]), y, cell_of(c[1])));
    return result;
}

static bool path_climbs(const MovePath *path)
{
    for (int i = 0; i < path->count; i++) {
        if (path->points[i].climbing) {
            return true;
        }
    }
    return false;
}

bool movement_path_controlled(const MovePath *path, int start_y)
{
    return path->count > 0 && !path->push && !path->slide && (path->end_y != start_y || path_climbs(path));
}

bool movement_path_auto(const MovePath *path, int segment)
{
    return path_climbs(path) && !path->points[segment].climbing;
}

static Vector3 segment_from(const MovePath *path, Vector3 origin, int segment)
{
    return segment == 0 ? origin : path->points[segment - 1].position;
}

float movement_path_length(const MovePath *path, Vector3 origin)
{
    float length = 0.0f;

    for (int i = 0; i < path->count; i++) {
        Vector3 a = segment_from(path, origin, i);
        Vector3 b = path->points[i].position;
        length += sqrtf((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y) + (b.z - a.z) * (b.z - a.z));
    }
    return length;
}

PathSpot movement_path_seek(const MovePath *path, Vector3 origin, float *s, float delta,
                            Vector3 *position, int *segment, float *t)
{
    float length = movement_path_length(path, origin);
    float rest;

    *s += delta;
    if (*s <= 0.0f) {
        *s = 0.0f;
        *position = origin;
        *segment = 0;
        *t = 0.0f;
        return PATH_AT_START;
    }
    if (*s >= length) {
        *s = length;
        *position = path->points[path->count - 1].position;
        *segment = path->count - 1;
        *t = 1.0f;
        return PATH_AT_END;
    }
    rest = *s;
    for (int i = 0; i < path->count; i++) {
        Vector3 a = segment_from(path, origin, i);
        Vector3 b = path->points[i].position;
        float seg = sqrtf((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y) + (b.z - a.z) * (b.z - a.z));
        if (rest <= seg || i == path->count - 1) {
            *t = seg > 0.0f ? rest / seg : 1.0f;
            *segment = i;
            position->x = a.x + (b.x - a.x) * *t;
            position->y = a.y + (b.y - a.y) * *t;
            position->z = a.z + (b.z - a.z) * *t;
            break;
        }
        rest -= seg;
    }
    return PATH_INSIDE;
}

int movement_path_input(const MovePath *path, int start_y, Vector2 want, int screen_y)
{
    if (want.x == 0.0f && want.y == 0.0f) {
        return 0;
    }
    Direction facing = path->points[0].facing;
    float dot = want.x * (float)DIR_DX[facing] + want.y * (float)DIR_DZ[facing];

    if (dot >= CLIMB_INPUT_DOT) {
        return 1;
    }
    if (dot <= -CLIMB_INPUT_DOT) {
        return -1;
    }
    return path->end_y > start_y ? screen_y : -screen_y;
}
