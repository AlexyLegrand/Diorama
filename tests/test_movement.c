#include <assert.h>
#include <stdio.h>
#include "raylib.h"
#include "world/level.h"
#include "core/settings.h"
#include "world/movement.h"
#include "world/platform.h"
#include "game/world.h"
#include "core/progress.h"
#include "core/i18n.h"
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

typedef struct {
    int x;
    int y;
    int z;
} Pos;

static Pos walk(Level *level, Pos pos, const char *moves)
{
    for (int i = 0; moves[i] != '\0'; i++) {
        Direction dir = DIR_NORTH;
        if (moves[i] == 'E') {
            dir = DIR_EAST;
        } else if (moves[i] == 'S') {
            dir = DIR_SOUTH;
        } else if (moves[i] == 'W') {
            dir = DIR_WEST;
        }
        MovePath path;
        bool ok = movement_plan(level, pos.x, pos.y, pos.z, dir, &path);
        if (!ok) {
            fprintf(stderr, "blocked at %d,%d,%d move %c\n", pos.x, pos.y, pos.z, moves[i]);
        }
        assert(ok);
        movement_apply(level, &path);
        pos.x = path.end_x;
        pos.y = path.end_y;
        pos.z = path.end_z;
    }
    return pos;
}

static Pos start_of(const Level *level)
{
    Pos pos = { level->start_x, level->start_y, level->start_z };
    return pos;
}

static void test_level_1(void)
{
    Level level;
    assert(level_load(&level, "tests/levels/mechanics_1.txt"));
    Pos pos = walk(&level, start_of(&level), "WWNNNEE");
    assert(pos.x == 2 && pos.y == 1 && pos.z == 1);
    pos = walk(&level, pos, "S");
    assert(pos.x == 2 && pos.y == 3 && pos.z == 2);
    assert(level.cells[pos.y][pos.x][pos.z].type == BLOCK_STAR);
    pos = walk(&level, pos, "N");
    assert(pos.x == 2 && pos.y == 1 && pos.z == 1);
    MovePath path;
    assert(!movement_plan(&level, 2, 1, 4, DIR_NORTH, &path) || path.end_y == 1);
}

static void test_level_2(void)
{
    Level level;
    assert(level_load(&level, "tests/levels/mechanics_2.txt"));
    Pos pos = walk(&level, start_of(&level), "EN");
    assert(pos.x == 3 && pos.y == 2 && pos.z == 2);
    pos = walk(&level, pos, "NWSE");
    assert(pos.x == 2 && pos.y == 3 && pos.z == 2);
    assert(level.cells[pos.y][pos.x][pos.z].type == BLOCK_STAR);
    pos = walk(&level, start_of(&level), "ENS");
    assert(pos.x == 3 && pos.y == 1 && pos.z == 4);
}

static void test_level_3(void)
{
    Level level;
    assert(level_load(&level, "tests/levels/mechanics_3.txt"));
    Pos pos = walk(&level, start_of(&level), "NNNNES");
    assert(pos.x == 1 && pos.y == 1 && pos.z == 1);
    assert(level.cells[1][1][2].type == BLOCK_CRATE);
    pos = walk(&level, pos, "WSE");
    assert(level.cells[0][2][2].type == BLOCK_CRATE);
    assert(level.cells[1][1][2].type == BLOCK_EMPTY);
    pos = walk(&level, pos, "EEEES");
    assert(pos.x == 5 && pos.y == 1 && pos.z == 3);
    assert(level.cells[pos.y][pos.x][pos.z].type == BLOCK_STAR);

    Level trap;
    assert(level_load(&trap, "tests/levels/mechanics_3.txt"));
    pos = walk(&trap, start_of(&trap), "NNNE");
    assert(trap.cells[0][2][1].type == BLOCK_CRATE);
    pos = walk(&trap, pos, "E");
    MovePath path;
    assert(!movement_plan(&trap, pos.x, pos.y, pos.z, DIR_EAST, &path));
}

static void test_level_4(void)
{
    Level level;
    assert(level_load(&level, "tests/levels/mechanics_4.txt"));
    Pos pos = walk(&level, start_of(&level), "NNN");
    assert(pos.x == 0 && pos.y == 1 && pos.z == 1);
    MovePath path;
    assert(!movement_plan(&level, pos.x, pos.y, pos.z, DIR_NORTH, &path));
    assert(!movement_plan(&level, 1, 1, 2, DIR_EAST, &path));

    PlatformMove move;
    GridPos player = { pos.x, pos.y, pos.z };
    assert(platform_rotate(&level, player, &move));
    assert(level.cells[0][2][2].type == BLOCK_PLATFORM);
    assert(level.cells[0][4][2].type == BLOCK_PLATFORM);
    assert(level.cells[0][3][1].type == BLOCK_EMPTY);
    pos = walk(&level, pos, "SEEEEEES");
    assert(pos.x == 6 && pos.y == 1 && pos.z == 3);
    assert(level.cells[pos.y][pos.x][pos.z].type == BLOCK_STAR);

    GridPos rider = { 3, 1, 2 };
    assert(!platform_rotate(&level, rider, &move));
}

static void test_input_direction(void)
{
    float yaw_south = 90.0f * DEG2RAD;
    assert(movement_input_direction(yaw_south, 0, 1) == DIR_NORTH);
    assert(movement_input_direction(yaw_south, 1, 0) == DIR_EAST);
    assert(movement_input_direction(yaw_south, 0, -1) == DIR_SOUTH);
    assert(movement_input_direction(yaw_south, -1, 0) == DIR_WEST);
    float yaw_diagonal = 45.0f * DEG2RAD;
    Direction up = movement_input_direction(yaw_diagonal, 0, 1);
    Direction right = movement_input_direction(yaw_diagonal, 1, 0);
    Direction down = movement_input_direction(yaw_diagonal, 0, -1);
    Direction left = movement_input_direction(yaw_diagonal, -1, 0);
    assert(up != right && up != down && up != left);
    assert(right != down && right != left && down != left);
}

static void test_world_map(void)
{
    Level map;
    assert(level_load(&map, "levels/world_1/map.txt"));
    assert(map.entrance_count == 4);
    Pos start = { map.start_x, map.start_y, map.start_z };
    Pos end = walk(&map, start, "W");
    GridPos first = map.entrances[0];
    assert(end.x == first.x && end.y == first.y && end.z == first.z);
}

static void test_world_1_portal(void)
{
    Level map;
    assert(level_load(&map, "levels/world_1/map.txt"));
    assert(map.has_portal_next && !map.has_portal_prev);
    GridPos last = map.entrances[map.entrance_count - 1];
    Pos pos = { last.x, last.y, last.z };
    pos = walk(&map, pos, "WWWWW");
    assert(pos.x == map.portal_next.x && pos.y == map.portal_next.y && pos.z == map.portal_next.z);
}

static Level ice_level(void)
{
    Level level;

    assert(level_load(&level, "tests/levels/ice.txt"));
    return level;
}

static void check_slide(int z, const char *moves, int end_x)
{
    Level level = ice_level();
    Pos pos = walk(&level, (Pos){ 0, 1, z }, moves);

    assert(pos.x == end_x && pos.y == 1 && pos.z == z);
}

static void test_ice_player_slides(void)
{
    MovePath path;
    Level level = ice_level();

    check_slide(0, "E", 6);
    check_slide(1, "E", 5);
    check_slide(2, "E", 6);
    check_slide(3, "E", 3);
    assert(level.cells[1][3][3].type == BLOCK_STAR);
    check_slide(4, "E", 3);
    assert(movement_plan(&level, 0, 1, 1, DIR_EAST, &path) && path.slide);
    assert(movement_plan(&level, 0, 1, 0, DIR_SOUTH, &path) && !path.slide);
    assert(movement_plan(&level, 6, 1, 0, DIR_WEST, &path) && path.slide && path.end_x == 0);
}

static void test_ice_crates(void)
{
    Level level = ice_level();
    Pos pos = walk(&level, (Pos){ 0, 1, 4 }, "EE");
    assert(pos.x == 4 && level.cells[1][6][4].type == BLOCK_CRATE);
    pos = walk(&level, (Pos){ 0, 1, 5 }, "EE");
    assert(pos.x == 4 && level.cells[0][6][5].type == BLOCK_CRATE);
    assert(level.cells[1][4][5].type == BLOCK_EMPTY && level.cells[1][6][5].type == BLOCK_EMPTY);
    pos = walk(&level, (Pos){ 0, 1, 6 }, "E");
    assert(pos.x == 1 && level.cells[1][6][6].type == BLOCK_CRATE);
    pos = walk(&level, (Pos){ 0, 1, 7 }, "E");
    assert(pos.x == 1 && level.cells[1][3][7].type == BLOCK_CRATE && level.cells[1][4][7].type == BLOCK_CRATE);
}

static bool has_free_neighbor(const Level *map, GridPos pad)
{
    static const int DX[4] = { 0, 1, 0, -1 };
    static const int DZ[4] = { 1, 0, -1, 0 };

    for (int i = 0; i < 4; i++) {
        int x = pad.x + DX[i];
        int z = pad.z + DZ[i];
        bool inside = x >= 0 && x < map->width && z >= 0 && z < map->depth && pad.y > 0;
        if (inside && map->cells[pad.y][x][z].type == BLOCK_EMPTY
            && BLOCK_INFO[map->cells[pad.y - 1][x][z].type].walkable_on) {
            return true;
        }
    }
    return false;
}

static void test_worlds_are_complete(void)
{
    WorldInfo worlds[WORLD_MAX];
    int count = worlds_load(worlds, WORLD_MAX, "levels/worlds.txt");
    assert(count >= 2);
    for (int w = 0; w < count; w++) {
        char path[WORLD_PATH_MAX];
        Level map;
        world_level_path(&worlds[w], WORLD_MAP, path, sizeof(path));
        assert(level_load(&map, path));
        assert(map.entrance_count > 0);
        assert(map.has_portal_prev == (w > 0));
        assert(map.has_portal_next == (w + 1 < count));
        assert(!map.has_portal_next || has_free_neighbor(&map, map.portal_next));
        assert(!map.has_portal_prev || has_free_neighbor(&map, map.portal_prev));
        for (int i = 0; i < map.entrance_count; i++) {
            Level level;
            world_level_path(&worlds[w], i, path, sizeof(path));
            if (!level_load(&level, path)) {
                fprintf(stderr, "missing level %s\n", path);
            }
            assert(level_load(&level, path));
        }
    }
}

static void test_level_size_limits(void)
{
    Level level;
    assert(level_load(&level, "tests/levels/max_size.txt"));
    assert(level.width == LEVEL_MAX_WIDTH && level.height == LEVEL_MAX_HEIGHT && level.depth == LEVEL_MAX_DEPTH);
    Pos pos = walk(&level, start_of(&level), "EEEEEEEEEEESSSSSSSSSSS");
    assert(pos.x == LEVEL_MAX_WIDTH - 1 && pos.z == LEVEL_MAX_DEPTH - 1);
    assert(!level_load(&level, "tests/levels/too_wide.txt"));
    assert(!level_load(&level, "tests/levels/too_high.txt"));
    assert(!level_load(&level, "tests/levels/too_deep.txt"));
}

static void format_signature(const char *text, char *out)
{
    int n = 0;

    for (const char *c = text; *c != '\0'; c++) {
        if (c[0] == '%' && c[1] != '\0') {
            out[n++] = c[1];
            c++;
        }
    }
    out[n] = '\0';
}

static void test_translations_are_complete(void)
{
    char signatures[TXT_COUNT][16];

    for (int lang = 0; lang < LANG_COUNT; lang++) {
        if (lang > 0) {
            settings_toggle_language();
        }
        for (int id = 0; id < TXT_COUNT; id++) {
            const char *text = tr((TextId)id);
            char signature[16];
            assert(text != NULL && text[0] != '\0');
            format_signature(text, signature);
            if (lang == 0) {
                strcpy(signatures[id], signature);
            } else if (strcmp(signatures[id], signature) != 0) {
                fprintf(stderr, "text %d: format %s vs %s\n", id, signatures[id], signature);
                assert(false);
            }
        }
    }
    settings_toggle_language();
}

static void test_progress_counters(void)
{
    Progress progress;

    progress_reset(&progress);
    assert(progress.seeds == 0 && progress.collectibles == 0 && progress_is_new(&progress));
    progress_complete_level(&progress, 0, 0);
    progress_complete_level(&progress, 0, 0);
    progress_complete_level(&progress, 1, 2);
    assert(progress.seeds == 2);
    progress_collect(&progress, 0, 1, 3);
    progress_collect(&progress, 0, 1, 3);
    progress_collect(&progress, 0, 1, 0);
    assert(progress.collectibles == 2);
    assert(progress_has_collectible(&progress, 0, 1, 3) && !progress_has_collectible(&progress, 0, 1, 2));
    assert(!progress_is_new(&progress));
}

#define SOLVER_MAX_CRATES 8
#define SOLVER_MAX_STATES (1 << 17)
#define SOLVER_TABLE (1 << 19)

typedef struct {
    int x;
    int y;
    int z;
    int rotations;
    int crate_count;
    GridPos crates[SOLVER_MAX_CRATES];
} SolverState;

typedef struct {
    bool reached[LEVEL_MAX_HEIGHT][LEVEL_MAX_WIDTH][LEVEL_MAX_DEPTH];
    bool star_reached;
    int states;
} SolverResult;

static int compare_cells(const void *a, const void *b)
{
    const GridPos *p = a;
    const GridPos *q = b;
    return (p->y - q->y) * 10000 + (p->x - q->x) * 100 + (p->z - q->z);
}

static uint64_t state_hash(const SolverState *s)
{
    uint64_t h = 1469598103934665603ull;
    int values[4 + 3 * SOLVER_MAX_CRATES];
    int n = 0;

    values[n++] = s->x;
    values[n++] = s->y;
    values[n++] = s->z;
    values[n++] = s->rotations % 4;
    for (int i = 0; i < s->crate_count; i++) {
        values[n++] = s->crates[i].x;
        values[n++] = s->crates[i].y;
        values[n++] = s->crates[i].z;
    }
    for (int i = 0; i < n; i++) {
        h = (h ^ (uint64_t)(values[i] + 1)) * 1099511628211ull;
    }
    return h | 1u;
}

static bool remember(uint64_t *table, uint64_t hash)
{
    size_t slot = (size_t)(hash % SOLVER_TABLE);

    while (table[slot] != 0) {
        if (table[slot] == hash) {
            return false;
        }
        slot = (slot + 1) % SOLVER_TABLE;
    }
    table[slot] = hash;
    return true;
}

static void collect_crates(const Level *level, SolverState *s)
{
    s->crate_count = 0;
    for (int y = 0; y < level->height; y++) {
        for (int x = 0; x < level->width; x++) {
            for (int z = 0; z < level->depth; z++) {
                if (level->cells[y][x][z].type == BLOCK_CRATE) {
                    assert(s->crate_count < SOLVER_MAX_CRATES);
                    s->crates[s->crate_count++] = (GridPos){ x, y, z };
                }
            }
        }
    }
    qsort(s->crates, (size_t)s->crate_count, sizeof(GridPos), compare_cells);
}

static void build_level(const Level *base, const SolverState *s, Level *level)
{
    PlatformMove move;

    *level = *base;
    for (int i = 0; i < s->crate_count; i++) {
        GridPos c = s->crates[i];
        level->cells[c.y][c.x][c.z] = (Cell){ BLOCK_CRATE, DIR_NORTH };
    }
    GridPos away = { -10, -10, -10 };
    for (int i = 0; i < s->rotations % 4; i++) {
        platform_rotate(level, away, &move);
    }
}

static bool facing_crank_cell(const Level *level, int x, int y, int z, Direction dir)
{
    static const int DX[4] = { [DIR_NORTH] = 0, [DIR_EAST] = 1, [DIR_SOUTH] = 0, [DIR_WEST] = -1 };
    static const int DZ[4] = { [DIR_NORTH] = -1, [DIR_EAST] = 0, [DIR_SOUTH] = 1, [DIR_WEST] = 0 };
    int cx = x + DX[dir];
    int cz = z + DZ[dir];

    if (cx < 0 || cx >= level->width || cz < 0 || cz >= level->depth) {
        return false;
    }
    Cell cell = level->cells[y][cx][cz];
    return cell.type == BLOCK_CRANK && cell.dir == (Direction)((dir + 2) % 4);
}

static void solve(const Level *start, SolverResult *result)
{
    Level base = *start;
    SolverState *queue = malloc(sizeof(SolverState) * SOLVER_MAX_STATES);
    uint64_t *table = calloc(SOLVER_TABLE, sizeof(uint64_t));
    SolverState first = { start->start_x, start->start_y, start->start_z, 0, 0, { { 0, 0, 0 } } };
    int head = 0;
    int tail = 0;

    assert(queue != NULL && table != NULL);
    memset(result, 0, sizeof(*result));
    collect_crates(start, &first);
    for (int i = 0; i < first.crate_count; i++) {
        GridPos c = first.crates[i];
        base.cells[c.y][c.x][c.z] = (Cell){ BLOCK_EMPTY, DIR_NORTH };
    }
    remember(table, state_hash(&first));
    queue[tail++] = first;
    while (head < tail) {
        SolverState s = queue[head++];
        Level level;
        build_level(&base, &s, &level);
        result->reached[s.y][s.x][s.z] = true;
        result->star_reached |= level.cells[s.y][s.x][s.z].type == BLOCK_STAR;
        for (int d = 0; d < 4; d++) {
            Level next = level;
            SolverState n = s;
            MovePath path;
            if (movement_plan(&next, s.x, s.y, s.z, (Direction)d, &path)) {
                movement_apply(&next, &path);
                if (path.slide) {
                    /* Lotus are picked up mid-slide: every crossed cell counts as reached. */
                    int dx = (path.end_x > s.x) - (path.end_x < s.x);
                    int dz = (path.end_z > s.z) - (path.end_z < s.z);
                    for (int x = s.x, z = s.z; x != path.end_x || z != path.end_z; ) {
                        x += dx;
                        z += dz;
                        result->reached[s.y][x][z] = true;
                    }
                }
                n.x = path.end_x;
                n.y = path.end_y;
                n.z = path.end_z;
                collect_crates(&next, &n);
            } else if (facing_crank_cell(&next, s.x, s.y, s.z, (Direction)d)) {
                PlatformMove move;
                GridPos player = { s.x, s.y, s.z };
                if (!platform_rotate(&next, player, &move)) {
                    continue;
                }
                n.rotations++;
            } else {
                continue;
            }
            if (remember(table, state_hash(&n))) {
                assert(tail < SOLVER_MAX_STATES);
                queue[tail++] = n;
            }
        }
    }
    result->states = tail;
    free(queue);
    free(table);
}

static void check_level_solvable(const char *path)
{
    Level level;
    SolverResult result;

    assert(level_load(&level, path));
    solve(&level, &result);
    if (!result.star_reached) {
        fprintf(stderr, "%s: golden seed unreachable\n", path);
    }
    assert(result.star_reached);
    for (int i = 0; i < level.collectible_count; i++) {
        GridPos c = level.collectibles[i];
        if (!result.reached[c.y][c.x][c.z]) {
            fprintf(stderr, "%s: lotus %d at %d,%d,%d unreachable\n", path, i, c.x, c.y, c.z);
        }
        assert(result.reached[c.y][c.x][c.z]);
    }
}

static void check_map_reachable(const char *path)
{
    Level map;
    SolverResult result;

    assert(level_load(&map, path));
    solve(&map, &result);
    for (int i = 0; i < map.entrance_count; i++) {
        GridPos e = map.entrances[i];
        if (!result.reached[e.y][e.x][e.z]) {
            fprintf(stderr, "%s: entrance %d unreachable\n", path, i + 1);
        }
        assert(result.reached[e.y][e.x][e.z]);
    }
}

static void test_solver_rejects_impossible_level(void)
{
    Level level;
    SolverResult result;

    assert(level_load(&level, "tests/levels/unsolvable.txt"));
    solve(&level, &result);
    assert(!result.star_reached);
}

static void test_every_level_is_solvable(void)
{
    WorldInfo worlds[WORLD_MAX];
    int count = worlds_load(worlds, WORLD_MAX, "levels/worlds.txt");

    for (int w = 0; w < count; w++) {
        char path[WORLD_PATH_MAX];
        Level map;
        world_level_path(&worlds[w], WORLD_MAP, path, sizeof(path));
        assert(level_load(&map, path));
        check_map_reachable(path);
        for (int i = 0; i < map.entrance_count; i++) {
            world_level_path(&worlds[w], i, path, sizeof(path));
            check_level_solvable(path);
        }
    }
}

static bool standable(const Level *level, int x, int y, int z)
{
    bool inside = x >= 0 && x < level->width && y > 0 && y < level->height && z >= 0 && z < level->depth;

    if (!inside) {
        return false;
    }
    BlockType type = level->cells[y][x][z].type;
    return (type == BLOCK_EMPTY || type == BLOCK_STAR || type == BLOCK_LADDER)
           && BLOCK_INFO[level->cells[y - 1][x][z].type].walkable_on;
}

static bool icy(const Level *level, int x, int y, int z)
{
    return level->cells[y - 1][x][z].type == BLOCK_ICE;
}

static int cell_index(float coord)
{
    return (int)floorf(coord + 0.5f);
}

static void walk_units(const Level *level, int y, Vector3 *pos, float dx, float dz, float length, WalkResult *last)
{
    int steps = (int)ceilf(length / 0.05f);

    for (int i = 0; i < steps; i++) {
        *last = movement_walk(level, y, pos, dx * 0.05f, dz * 0.05f);
        if (last->crossed_ice) {
            return;
        }
    }
}

static void test_walk_collision(void)
{
    Level level;
    Vector3 pos;
    WalkResult result = {0};

    assert(level_load(&level, "tests/levels/mechanics_1.txt"));
    pos = (Vector3){ (float)level.start_x, (float)level.start_y, (float)level.start_z };
    walk_units(&level, level.start_y, &pos, 0.0f, -1.0f, 3.0f, &result);
    assert(fabsf(pos.z - (2.5f + WALK_WALL_RADIUS)) < 1e-3f && result.blocked[DIR_NORTH]);
    pos = (Vector3){ (float)level.start_x, (float)level.start_y, (float)level.start_z };
    walk_units(&level, level.start_y, &pos, 0.0f, 1.0f, 3.0f, &result);
    assert(fabsf(pos.z - (4.5f - WALK_EDGE_RADIUS)) < 1e-3f && result.blocked[DIR_SOUTH]);
    assert(!result.blocked[DIR_NORTH] && !result.blocked[DIR_EAST]);
}

static void test_walk_no_corner_cut(void)
{
    Level level;
    Vector3 pos = { 0.0f, 1.0f, 0.0f };

    assert(level_parse(&level, "###\n###\n###\n\n@#.\n#..\n...", "corner"));
    for (int i = 0; i < 40; i++) {
        movement_walk(&level, 1, &pos, 0.05f, 0.05f);
        assert(cell_index(pos.x) == 0 && cell_index(pos.z) == 0);
    }
}

static void test_walk_lane_assist(void)
{
    Level level;
    Vector3 pos;
    WalkResult result = {0};

    assert(level_parse(&level, "#####\n#####\n#####\n#####\n#####\n\n..###\n..###\n@....\n..###\n..###", "mouth"));
    pos = (Vector3){ 0.0f, 1.0f, 2.35f };
    walk_units(&level, 1, &pos, 1.0f, 0.0f, 3.0f, &result);
    assert(cell_index(pos.x) >= 3 && cell_index(pos.z) == 2);
}

static void test_walk_graph_matches_grid_level(const Level *level)
{
    static const int DX[4] = { 0, 1, 0, -1 };
    static const int DZ[4] = { -1, 0, 1, 0 };

    for (int y = 1; y < level->height; y++) {
        for (int x = 0; x < level->width; x++) {
            for (int z = 0; z < level->depth; z++) {
                if (!standable(level, x, y, z) || icy(level, x, y, z)) {
                    continue;
                }
                for (int d = 0; d < 4; d++) {
                    Vector3 pos = { (float)x, (float)y, (float)z };
                    WalkResult result = {0};
                    int nx = x + DX[d];
                    int nz = z + DZ[d];
                    walk_units(level, y, &pos, (float)DX[d], (float)DZ[d], 1.0f, &result);
                    bool open = standable(level, nx, y, nz);
                    int end_x = cell_index(pos.x);
                    int end_z = cell_index(pos.z);
                    if (result.crossed_ice) {
                        assert(open && result.from.x == x && result.from.z == z);
                    } else if (open) {
                        assert(end_x == nx && end_z == nz);
                    } else {
                        assert(end_x == x && end_z == z);
                    }
                }
            }
        }
    }
}

static void test_walk_fuzz_level(const Level *level)
{
    int y = level->start_y;

    for (int walkn = 0; walkn < 2000; walkn++) {
        Vector3 pos = { (float)level->start_x, (float)y, (float)level->start_z };
        for (int i = 0; i < 200; i++) {
            float angle = (float)(rand() % 8) * (PI / 4.0f);
            float length = 0.2f * (float)(rand() % 100 + 1) / 100.0f;
            WalkResult result = movement_walk(level, y, &pos, cosf(angle) * length, sinf(angle) * length);
            assert(standable(level, cell_index(pos.x), y, cell_index(pos.z)));
            if (result.crossed_ice) {
                pos.x = (float)cell_index(pos.x);
                pos.z = (float)cell_index(pos.z);
            }
        }
    }
}

static void for_each_level(void (*check)(const Level *level))
{
    WorldInfo worlds[WORLD_MAX];
    int count = worlds_load(worlds, WORLD_MAX, "levels/worlds.txt");

    for (int w = 0; w < count; w++) {
        char path[WORLD_PATH_MAX];
        Level map;
        world_level_path(&worlds[w], WORLD_MAP, path, sizeof(path));
        assert(level_load(&map, path));
        check(&map);
        for (int i = 0; i < map.entrance_count; i++) {
            Level level;
            world_level_path(&worlds[w], i, path, sizeof(path));
            assert(level_load(&level, path));
            check(&level);
        }
    }
}

static void test_walk_graph_matches_grid(void)
{
    for_each_level(test_walk_graph_matches_grid_level);
}

static void test_walk_fuzz(void)
{
    srand(12345u);
    for_each_level(test_walk_fuzz_level);
}

static void test_key_rebind_swaps_conflict(void)
{
    settings_reset_keys();
    int old_up = settings_key(ACTION_UP);
    int down = settings_key(ACTION_DOWN);
    settings_set_key(ACTION_UP, down);
    assert(settings_key(ACTION_UP) == down);
    assert(settings_key(ACTION_DOWN) == old_up);
    settings_reset_keys();
}

int main(void)
{
    SetTraceLogLevel(LOG_WARNING);
    test_level_1();
    test_level_2();
    test_level_3();
    test_level_4();
    test_input_direction();
    test_world_map();
    test_world_1_portal();
    test_ice_player_slides();
    test_ice_crates();
    test_worlds_are_complete();
    test_level_size_limits();
    test_translations_are_complete();
    test_progress_counters();
    test_solver_rejects_impossible_level();
    check_level_solvable("tests/levels/ice_solve.txt");
    test_every_level_is_solvable();
    test_key_rebind_swaps_conflict();
    test_walk_collision();
    test_walk_no_corner_cut();
    test_walk_lane_assist();
    test_walk_graph_matches_grid();
    test_walk_fuzz();
    printf("movement tests OK\n");
    return 0;
}
