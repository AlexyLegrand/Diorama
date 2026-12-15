#include <assert.h>
#include <stdio.h>
#include "raylib.h"
#include "world/level.h"
#include "core/settings.h"
#include "world/movement.h"
#include "world/platform.h"
#include "entities/burr.h"
#include "world/solver.h"
#include "game/world.h"
#include "core/progress.h"
#include "core/i18n.h"
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <stddef.h>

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
    assert(map.entrance_count == 6);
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

static bool level_has(const Level *level, BlockType type)
{
    for (int y = 0; y < level->height; y++) {
        for (int x = 0; x < level->width; x++) {
            for (int z = 0; z < level->depth; z++) {
                if (level->cells[y][x][z].type == type) {
                    return true;
                }
            }
        }
    }
    return false;
}

static void test_challenges(void)
{
    WorldInfo fixture = { .dir = "../tests/levels/chal" };
    WorldInfo bad = { .dir = "../tests/levels/chal_bad" };
    WorldInfo worlds[WORLD_MAX];
    Challenge c[LEVEL_MAX_ENTRANCES];
    RunStats run = { 3, 3, 0, 4, 2, 59.0f };

    assert(challenges_load(&fixture, c));
    assert(c[0].type == CHALLENGE_PETALS && c[1].type == CHALLENGE_NOHIT && c[2].value == 4 && c[5].type == CHALLENGE_NONE);
    for (int i = 0; i < 5; i++) {
        assert(challenge_met(c[i], &run));
    }
    run = (RunStats){ 2, 3, 1, 5, 3, 60.0f };
    for (int i = 0; i < 5; i++) {
        assert(!challenge_met(c[i], &run));
    }
    assert(!challenges_load(&bad, c));

    /* real worlds: each line must fit its level */
    int count = worlds_load(worlds, WORLD_MAX, "levels/worlds.txt");
    for (int w = 0; w < count; w++) {
        char path[WORLD_PATH_MAX];
        assert(challenges_load(&worlds[w], c));
        for (int i = 0; i < LEVEL_MAX_ENTRANCES; i++) {
            if (c[i].type == CHALLENGE_NONE) {
                continue;
            }
            Level level;
            world_level_path(&worlds[w], i, path, sizeof(path));
            assert(level_load(&level, path));
            assert(c[i].type != CHALLENGE_PETALS || level.petal_count > 0);
            assert(c[i].type != CHALLENGE_NOHIT || level.enemy_count > 0);
            assert(c[i].type != CHALLENGE_PUSHES || level_has(&level, BLOCK_CRATE));
            assert(c[i].type != CHALLENGE_CRANKS || level_has(&level, BLOCK_CRANK));
        }
    }
}

static void test_progress_v4(void)
{
    Progress p;

    progress_reset(&p);
    progress_set_petals(&p, 0, 0, 10);
    progress_set_petals(&p, 0, 0, 4);  /* a worse run never lowers the best */
    progress_set_petals(&p, 0, 1, 7);
    assert(p.petals == 17 && p.petal_best[0][0] == 10);
    progress_complete_challenge(&p, 0, 0);
    assert(p.challenge[0][0] && !p.challenge[0][1]);
}

/* A version 3 image (the v4 struct minus its appended tail) loads with its progress intact. */
static void test_progress_migrates_v3(void)
{
    Progress p;
    size_t v3 = offsetof(Progress, challenge);

    progress_reset(&p);
    p.version = 3;
    p.seeds = 2;
    p.collectibles = 1;
    p.completed[0][0] = true;
    p.collected[0][0] = 1u;
    progress_from_data(&p, (const unsigned char *)&p, 0);  /* an empty image is a new game */
    assert(p.seeds == 0);
    progress_reset(&p);
    p.version = 3;
    p.seeds = 2;
    p.collectibles = 1;
    p.completed[0][0] = true;
    p.collected[0][0] = 1u;
    Progress loaded;
    progress_from_data(&loaded, (const unsigned char *)&p, (int)v3);
    assert(loaded.version == 4 && loaded.seeds == 2 && loaded.collectibles == 1 && loaded.completed[0][0] && loaded.collected[0][0] == 1u);
    assert(loaded.petals == 0 && !loaded.challenge[0][0]);
}

/* The solver is the game's own code (src/world/solver.c); its rule tests live in tests/test_solver.c. */
static void solve(const Level *level, SolverResult *result)
{
    SolverOptions options = { 0, 0.0, false };

    solver_run(level, &options, result);
    assert(result->status != SOLVER_INVALID_LEVEL && result->status != SOLVER_INCOMPLETE);
}

static void check_level_solvable(const char *path)
{
    Level level;
    SolverResult result;

    assert(level_load(&level, path));
    solve(&level, &result);
    if (!result.goal_reachable) {
        fprintf(stderr, "%s: golden seed unreachable\n", path);
    }
    assert(result.goal_reachable);
    for (int i = 0; i < level.collectible_count; i++) {
        GridPos c = level.collectibles[i];
        if (!result.reached[c.y][c.x][c.z]) {
            fprintf(stderr, "%s: lotus %d at %d,%d,%d unreachable\n", path, i, c.x, c.y, c.z);
        }
        assert(result.reached[c.y][c.x][c.z]);
    }
    solver_result_free(&result);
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
    solver_result_free(&result);
}

static void test_solver_rejects_impossible_level(void)
{
    Level level;
    SolverResult result;

    assert(level_load(&level, "tests/levels/unsolvable.txt"));
    solve(&level, &result);
    assert(!result.goal_reachable && result.status == SOLVER_UNSOLVABLE);
    solver_result_free(&result);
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

static void test_materials_and_edge_props(void)
{
    Level level;

    assert(level_parse(&level, "SWK#\n\n@=!H", "materials"));
    for (int x = 0; x < 4; x++) {
        assert(level.cells[0][x][0].type == BLOCK_GROUND);
        assert(level.material[0][x][0] == (x < 3 ? x + 1 : 0));
    }
    assert(level.decor_count == 3);
    assert(level.decor[0].kind == VEG_FENCE && level.cells[1][1][0].type == BLOCK_EMPTY);
    assert(level.decor[1].kind == VEG_SIGN && level.cells[1][2][0].type == BLOCK_PROP);
    assert(level.decor[2].kind == VEG_PILLAR && level.cells[1][3][0].type == BLOCK_PROP);
    assert(movement_can_stand(&level, 1, 1, 0));
    assert(!movement_can_stand(&level, 2, 1, 0));
    assert(!movement_can_stand(&level, 3, 1, 0));
}

/* Runs the Burrs for `seconds`; returns the OR of the events and the x range reached by the first Burr. */
static int burr_run(const Level *level, float seconds, int *min_x, int *max_x)
{
    int events = 0;
    int count;
    const Burr *list = burrs_list(&count);

    *min_x = 99;
    *max_x = -1;
    for (float t = 0.0f; t < seconds; t += 0.05f) {
        events |= burrs_update(level, 0.05f, false);
        for (int i = 0; i < count; i++) {
            for (int j = i + 1; j < count; j++) {
                assert(list[i].cell.x != list[j].cell.x || list[i].cell.z != list[j].cell.z);
            }
        }
        *min_x = list[0].cell.x < *min_x ? list[0].cell.x : *min_x;
        *max_x = list[0].cell.x > *max_x ? list[0].cell.x : *max_x;
    }
    return events;
}

static void test_burr(void)
{
    Level level;
    int lo;
    int hi;

    assert(level_parse(&level, "####\n\n@X..", "edge"));  /* void edge at x=4 */
    assert(level.enemy_count == 1 && level.cells[1][1][0].type == BLOCK_EMPTY);
    burrs_reset(&level);
    assert(burr_run(&level, 8.0f, &lo, &hi) & BURR_EVENT_TURN);
    assert(lo == 0 && hi == 3);  /* the lane is the whole walkable row */

    assert(level_parse(&level, "#####\n\n@X.#.", "wall"));
    burrs_reset(&level);
    burr_run(&level, 8.0f, &lo, &hi);
    assert(hi == 2);

    assert(level_parse(&level, "#####\n\n@X.c.", "crate"));
    burrs_reset(&level);
    burr_run(&level, 8.0f, &lo, &hi);
    assert(hi == 2);

    assert(level_parse(&level, "#####\n\n@XX..", "pair"));  /* never share a cell (checked every step) */
    burrs_reset(&level);
    burr_run(&level, 12.0f, &lo, &hi);

    /* a pushed crate cannot enter a Burr cell; a fallen one knocks the Burr out */
    assert(level_parse(&level, "#####\n\n@c.X.", "push"));
    MovePath path;
    assert(movement_plan(&level, 0, 1, 0, DIR_EAST, &path) && path.push);
    level.crate_blocked[1][2][0] = true;
    assert(!movement_plan(&level, 0, 1, 0, DIR_EAST, &path));
    level.crate_blocked[1][2][0] = false;
    burrs_reset(&level);
    level.cells[1][3][0].type = BLOCK_CRATE;
    assert(burrs_update(&level, 0.05f, true) == 0);
    assert(burrs_update(&level, 0.05f, false) & BURR_EVENT_POOF);
    assert(!burrs_hit((Vector3){ 3.0f, 1.0f, 0.0f }));

    assert(level_parse(&level, "#####\n\n@.X..", "hit"));
    burrs_reset(&level);
    assert(burrs_hit((Vector3){ 2.5f, 1.0f, 0.0f }) && !burrs_hit((Vector3){ 2.7f, 1.0f, 0.0f}));
    assert(!burrs_hit((Vector3){ 2.0f, 2.0f, 0.0f }));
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

static void test_path_input(void)
{
    MovePath ladder = { .count = 2, .end_y = 3 };
    MovePath stairs = { .count = 3, .end_y = 0 };
    Vector2 north = { 0.0f, -1.0f };
    Vector2 south = { 0.0f, 1.0f };
    Vector2 east = { 1.0f, 0.0f };
    Vector2 diagonal = { 0.707f, -0.707f };

    ladder.points[0].facing = DIR_NORTH;
    ladder.points[0].climbing = true;
    stairs.points[0].facing = DIR_EAST;
    assert(movement_path_input(&ladder, 1, north, 0) == 1);
    assert(movement_path_input(&ladder, 1, south, 0) == -1);
    assert(movement_path_input(&ladder, 1, east, 1) == 1);
    assert(movement_path_input(&ladder, 1, east, -1) == -1);
    assert(movement_path_input(&ladder, 1, east, 0) == 0);
    assert(movement_path_input(&ladder, 1, (Vector2){0}, 1) == 0);
    assert(movement_path_input(&ladder, 1, diagonal, 0) == 1);
    assert(movement_path_input(&stairs, 1, east, 0) == 1);
    assert(movement_path_input(&stairs, 1, (Vector2){ -1.0f, 0.0f }, 0) == -1);
    assert(movement_path_input(&stairs, 1, north, 1) == -1);
    assert(movement_path_input(&stairs, 1, south, -1) == 1);
}

static void check_controlled_level(const Level *level, int *ladders, int *stairs)
{
    for (int y = 1; y < level->height; y++) {
        for (int x = 0; x < level->width; x++) {
            for (int z = 0; z < level->depth; z++) {
                for (int d = 0; d < 4; d++) {
                    MovePath path;
                    if (!standable(level, x, y, z) || !movement_plan(level, x, y, z, (Direction)d, &path)) {
                        continue;
                    }
                    bool climbs = false;
                    for (int i = 0; i < path.count; i++) {
                        climbs = climbs || path.points[i].climbing;
                    }
                    bool controlled = movement_path_controlled(&path, y);
                    assert(controlled == (!path.push && !path.slide && (climbs || path.end_y != y)));
                    *ladders += controlled && climbs;
                    *stairs += controlled && !climbs;
                    for (int i = 0; i < path.count; i++) {
                        assert(movement_path_auto(&path, i) == (controlled && climbs && !path.points[i].climbing));
                    }
                }
            }
        }
    }
}

static void test_path_controlled(void)
{
    const char *files[] = { "tests/levels/mechanics_1.txt", "tests/levels/mechanics_2.txt" };
    int ladders = 0;
    int stairs = 0;

    for (int i = 0; i < 2; i++) {
        Level level;
        assert(level_load(&level, files[i]));
        check_controlled_level(&level, &ladders, &stairs);
    }
    assert(ladders > 0 && stairs > 0);
}

static float path_distance(Vector3 a, Vector3 b)
{
    return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
}

static void check_seek(const MovePath *path, Vector3 origin)
{
    float length = movement_path_length(path, origin);
    Vector3 end = { (float)path->end_x, (float)path->end_y, (float)path->end_z };
    Vector3 position;
    int segment;
    float t;
    float s = 0.0f;

    assert(movement_path_seek(path, origin, &s, length + 1.0f, &position, &segment, &t) == PATH_AT_END);
    assert(path_distance(position, end) < 1e-5f);
    assert(movement_path_seek(path, origin, &s, -(length + 1.0f), &position, &segment, &t) == PATH_AT_START);
    assert(path_distance(position, origin) < 1e-5f);

    Vector3 last = origin;
    for (int i = 0; i < 200; i++) {
        float delta = ((float)(rand() % 601) - 300.0f) / 1000.0f;
        PathSpot spot = movement_path_seek(path, origin, &s, delta, &position, &segment, &t);
        assert((spot == PATH_INSIDE) == (s > 0.0f && s < length));
        assert(segment >= 0 && segment < path->count && t >= 0.0f && t <= 1.0f);
        assert(path_distance(position, last) <= fabsf(delta) + 1e-4f);
        last = position;
        float lo = fminf(origin.y, end.y) - 1e-4f;
        float hi = fmaxf(origin.y, end.y) + 1e-4f;
        assert(position.y >= lo && position.y <= hi);
    }
}

static void test_path_seek_level(const Level *level)
{
    for (int y = 1; y < level->height; y++) {
        for (int x = 0; x < level->width; x++) {
            for (int z = 0; z < level->depth; z++) {
                for (int d = 0; d < 4; d++) {
                    MovePath path;
                    if (!standable(level, x, y, z) || !movement_plan(level, x, y, z, (Direction)d, &path)
                        || !movement_path_controlled(&path, y)) {
                        continue;
                    }
                    check_seek(&path, (Vector3){ (float)x, (float)y, (float)z });
                }
            }
        }
    }
}

static void test_path_seek_ends(void)
{
    srand(777u);
    for_each_level(test_path_seek_level);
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

static void test_camera_view_key(void)
{
    settings_reset_keys();
    assert(settings_key(ACTION_CAMERA_VIEW) == KEY_C);
    int up = settings_key(ACTION_UP);
    settings_set_key(ACTION_CAMERA_VIEW, up);
    assert(settings_key(ACTION_CAMERA_VIEW) == up);
    assert(settings_key(ACTION_UP) == KEY_C);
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
    test_progress_v4();
    test_progress_migrates_v3();
    test_challenges();
    test_solver_rejects_impossible_level();
    check_level_solvable("tests/levels/ice_solve.txt");
    test_every_level_is_solvable();
    test_key_rebind_swaps_conflict();
    test_camera_view_key();
    test_materials_and_edge_props();
    test_burr();
    test_walk_collision();
    test_walk_no_corner_cut();
    test_walk_lane_assist();
    test_walk_graph_matches_grid();
    test_walk_fuzz();
    test_path_input();
    test_path_controlled();
    test_path_seek_ends();
    printf("movement tests OK\n");
    return 0;
}
