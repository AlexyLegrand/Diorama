/* Level solver tests: one rule per tiny level in tests/levels/solver/, then conformance replays on every real level. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "world/level.h"
#include "world/movement.h"
#include "world/platform.h"
#include "world/solver.h"
#include "world/switches.h"
#include "game/world.h"
#include "core/progress.h"


static const char *const KIND_LETTERS = "WUDLlPSC";  /* SolverActionKind order: walk, stairs up/down, ladder up/down, push, slide, crank */

static Level load(const char *name)
{
    char path[128];
    Level level;

    snprintf(path, sizeof(path), "tests/levels/solver/%s.txt", name);
    assert(level_load(&level, path));
    return level;
}

static void run(const Level *level, int max_states, bool collectibles, SolverResult *result)
{
    SolverOptions options = { max_states, 0.0, collectibles };

    solver_run(level, &options, result);
}

static void kinds_of(const SolverPlan *plan, char *out)
{
    for (int i = 0; i < plan->count; i++) {
        out[i] = KIND_LETTERS[plan->items[i].kind];
    }
    out[plan->count] = '\0';
}

/* Plays a plan with the game's own rules (movement_plan, platform_rotate) and checks every step. Returns the lotus mask. */
static uint32_t replay(const Level *start, const SolverPlan *plan, GridPos *end)
{
    Level level = *start;
    GridPos pos = { start->start_x, start->start_y, start->start_z };
    uint32_t mask = 0;

    for (int i = 0; i < plan->count; i++) {
        const SolverAction *a = &plan->items[i];
        MovePath path;
        switches_apply(&level, pos, NULL, 0);
        assert(a->from.x == pos.x && a->from.y == pos.y && a->from.z == pos.z);
        if (a->kind == SOLVER_ACTION_CRANK) {
            PlatformMove move;
            assert(!movement_plan(&level, pos.x, pos.y, pos.z, a->dir, &path));
            assert(movement_facing_crank(&level, pos.x, pos.y, pos.z, a->dir));
            assert(platform_rotate(&level, pos, &move));
            continue;
        }
        assert(movement_plan(&level, pos.x, pos.y, pos.z, a->dir, &path));
        assert(path.push == (a->kind == SOLVER_ACTION_PUSH) && path.slide == (a->kind == SOLVER_ACTION_SLIDE));
        if (path.push) {
            assert(path.crate_from.x == a->crate_from.x && path.crate_from.y == a->crate_from.y);
            assert(path.crate_to.x == a->crate_to.x && path.crate_to.y == a->crate_to.y && path.crate_to.z == a->crate_to.z);
        }
        movement_apply(&level, &path);
        /* Lotus rule of game.c: the end cell, plus every cell crossed during a slide. */
        int dx = (path.end_x > pos.x) - (path.end_x < pos.x);
        int dz = (path.end_z > pos.z) - (path.end_z < pos.z);
        for (int x = pos.x, z = pos.z; path.slide && (x != path.end_x || z != path.end_z);) {
            x += dx;
            z += dz;
            for (int k = 0; k < level.collectible_count; k++) {
                GridPos c = level.collectibles[k];
                mask |= (c.x == x && c.y == pos.y && c.z == z) ? 1u << k : 0u;
            }
        }
        pos = (GridPos){ path.end_x, path.end_y, path.end_z };
        for (int k = 0; k < level.collectible_count; k++) {
            GridPos c = level.collectibles[k];
            mask |= (c.x == pos.x && c.y == pos.y && c.z == pos.z) ? 1u << k : 0u;
        }
        assert(pos.x == a->to.x && pos.y == a->to.y && pos.z == a->to.z);
    }
    *end = pos;
    return mask;
}

static uint32_t plan_mask(const SolverPlan *plan)
{
    uint32_t mask = 0;

    for (int i = 0; i < plan->count; i++) {
        mask |= plan->items[i].lotus_gained;
    }
    return mask;
}

static void check_replay(const Level *level, const SolverPlan *plan)
{
    GridPos end;
    uint32_t mask = replay(level, plan, &end);

    assert(mask == plan_mask(plan));
    assert(level->cells[end.y][end.x][end.z].type == BLOCK_STAR);
}

typedef struct {
    const char *name;
    SolverStatus status;
    const char *kinds;  /* optimal solution, one letter per action (KIND_LETTERS) */
} RuleCase;

static void test_rules(void)
{
    static const RuleCase CASES[] = {
        { "walk", SOLVER_SOLVED, "WWW" },
        { "blocked", SOLVER_UNSOLVABLE, "" },          /* a ground block in the way */
        { "plate", SOLVER_SOLVED, "WWWW" },                /* stepping on a plate lowers the toggle block */
        { "plate_blocked", SOLVER_UNSOLVABLE, "" },    /* a raised toggle block without its plate */
        { "gap", SOLVER_UNSOLVABLE, "" },              /* no floor to walk onto */
        { "stairs_up", SOLVER_SOLVED, "U" },
        { "stairs_wrong", SOLVER_UNSOLVABLE, "" },     /* stairs facing the wrong way are a wall */
        { "stairs_down", SOLVER_SOLVED, "D" },
        { "ladder_up", SOLVER_SOLVED, "WL" },
        { "ladder_down", SOLVER_SOLVED, "lW" },
        { "push", SOLVER_SOLVED, "PPWW" },
        { "push_blocked", SOLVER_UNSOLVABLE, "" },     /* a crate cannot push another crate */
        { "crate_fall", SOLVER_SOLVED, "PWW" },        /* the crate fills the pit */
        { "slide", SOLVER_SOLVED, "SW" },
        { "slide_star", SOLVER_SOLVED, "S" },          /* a slide stops on the golden seed */
        { "crank", SOLVER_SOLVED, "WCWWWWWW" },
        { "crank_blocked", SOLVER_UNSOLVABLE, "" },    /* the platform cannot turn into a solid block */
    };

    for (size_t i = 0; i < sizeof(CASES) / sizeof(CASES[0]); i++) {
        Level level = load(CASES[i].name);
        SolverResult result;
        char kinds[64];

        run(&level, 0, false, &result);
        kinds_of(&result.solution, kinds);
        if (result.status != CASES[i].status || strcmp(kinds, CASES[i].kinds) != 0) {
            fprintf(stderr, "%s: got %s '%s'\n", CASES[i].name, solver_status_name(result.status), kinds);
        }
        assert(result.status == CASES[i].status && strcmp(kinds, CASES[i].kinds) == 0);
        assert(result.search_complete && result.limit == SOLVER_LIMIT_NONE);
        assert(result.optimal_cost == (int)strlen(CASES[i].kinds) || result.status == SOLVER_UNSOLVABLE);
        assert(result.goal_reachable == (result.status == SOLVER_SOLVED));
        if (result.status == SOLVER_SOLVED) {
            check_replay(&level, &result.solution);
        }
        solver_result_free(&result);
    }
}

static void test_crate_details(void)
{
    Level level = load("crate_fall");
    SolverResult result;

    run(&level, 0, false, &result);
    assert(result.solution.items[0].crate_from.y == 1 && result.solution.items[0].crate_to.y == 0);
    assert(result.solution.items[0].crate_to.x == 2);
    solver_result_free(&result);
    level = load("push");
    run(&level, 0, false, &result);
    assert(result.solution.items[1].crate_to.x == 3 && result.solution.items[1].crate_to.y == 1);
    solver_result_free(&result);
}

static void test_lotus(void)
{
    SolverResult result;
    Level level = load("lotus");

    run(&level, 0, true, &result);
    assert(result.lotus_count == 1 && result.lotus[0].reachable && result.lotus[0].cost == 1);
    assert(result.lotus[0].on_solution && result.collect.status == SOLVER_SOLVED && result.collect.cost == 3);
    solver_result_free(&result);

    level = load("lotus_slide");  /* picked up mid-slide, never a stopping cell */
    run(&level, 0, false, &result);
    assert(result.lotus[0].reachable && result.lotus[0].cost == 1 && result.lotus[0].on_solution);
    assert(result.solution.items[0].kind == SOLVER_ACTION_SLIDE && result.solution.items[0].lotus_gained == 1u);
    solver_result_free(&result);

    level = load("lotus_optional");  /* winning does not need the lotus; collecting it costs more */
    run(&level, 0, true, &result);
    assert(result.status == SOLVER_SOLVED && result.optimal_cost == 2 && !result.lotus[0].on_solution);
    assert(result.lotus[0].reachable && result.lotus[0].win_cost == 4 && result.collect.cost == 4);
    check_replay(&level, &result.collect.plan);
    assert(replay(&level, &result.collect.plan, &(GridPos){0}) == 1u);
    solver_result_free(&result);

    level = load("lotus_unreachable");
    run(&level, 0, true, &result);
    assert(result.status == SOLVER_SOLVED && !result.lotus[0].reachable && result.lotus[0].cost == -1);
    assert(result.collect.ran && result.collect.status == SOLVER_UNSOLVABLE && result.collect.cost == -1);
    solver_result_free(&result);
}

static void test_deadlocks(void)
{
    SolverResult result;
    Level level = load("deadlock");
    GridPos end;

    run(&level, 0, false, &result);
    assert(result.status == SOLVER_SOLVED && result.search_complete && result.deadlocks.analyzed);
    assert(result.deadlocks.dead_states > 0 && result.deadlocks.dead_entries > 0);
    assert(result.deadlocks.one_way_states > 0);  /* pushing the crate east cannot be undone but still wins */
    assert(result.deadlocks.example.count > 0);
    replay(&level, &result.deadlocks.example, &end);
    solver_result_free(&result);

    level = load("push");  /* one-way pushes, no dead end */
    run(&level, 0, false, &result);
    assert(result.deadlocks.analyzed && result.deadlocks.dead_states == 0 && result.deadlocks.example.count == 0);
    solver_result_free(&result);

    level = load("blocked");  /* nothing to analyze without a reachable goal */
    run(&level, 0, false, &result);
    assert(!result.deadlocks.analyzed);
    solver_result_free(&result);
}

static void test_search_counts_and_limits(void)
{
    SolverResult a;
    SolverResult b;
    Level level = load("walk");

    run(&level, 0, false, &a);  /* 4 cells; the seed ends the level, so 3 states are expanded; walking back is deduplicated */
    assert(a.states_visited == 4 && a.states_expanded == 3 && a.transitions_examined == 12 && a.transitions_valid == 5);
    run(&level, 0, false, &b);
    assert(a.states_visited == b.states_visited && a.optimal_cost == b.optimal_cost);
    assert(memcmp(a.solution.items, b.solution.items, sizeof(SolverAction) * (size_t)a.solution.count) == 0);
    solver_result_free(&a);
    solver_result_free(&b);

    assert(level_load(&level, "tests/levels/unsolvable.txt"));
    run(&level, 3, false, &a);  /* capped: never report UNSOLVABLE */
    assert(a.status == SOLVER_INCOMPLETE && !a.search_complete && a.limit == SOLVER_LIMIT_MAX_STATES);
    assert(a.states_visited == 3);
    solver_result_free(&a);
    run(&level, 0, false, &a);
    assert(a.status == SOLVER_UNSOLVABLE && a.search_complete);
    solver_result_free(&a);
}

static void test_invalid_levels(void)
{
    SolverResult result;
    Level level;

    memset(&level, 0, sizeof(level));
    run(&level, 0, false, &result);
    assert(result.status == SOLVER_INVALID_LEVEL && result.error[0] != '\0');
    solver_result_free(&result);

    /* 13 crates: more than the solver state holds */
    assert(level_parse(&level, "############\n############\n\n@ccccccccccc\nccc.........\n", "inline"));
    run(&level, 0, false, &result);
    assert(result.status == SOLVER_INVALID_LEVEL && strstr(result.error, "crates") != NULL);
    solver_result_free(&result);

    assert(!level_parse(&level, "..\n.\n", "inline"));
}

static void check_real_level(const char *path, bool is_map)
{
    Level level;
    SolverResult result;

    assert(level_load(&level, path));
    run(&level, 0, !is_map, &result);
    assert(result.status != SOLVER_INVALID_LEVEL && result.search_complete);
    for (int i = 0; i < level.petal_count; i++) {
        GridPos p = level.petals[i];
        if (!result.reached[p.y][p.x][p.z]) {
            fprintf(stderr, "petal %d unreachable on %s\n", i, path);
        }
        assert(result.reached[p.y][p.x][p.z]);
    }
    if (!is_map) {
        assert(result.status == SOLVER_SOLVED);
        check_replay(&level, &result.solution);
        /* Every lotus must be collectable and the level still winnable afterwards. */
        if (!(result.collect.ran && result.collect.status == SOLVER_SOLVED)) {
            fprintf(stderr, "collect-all-then-win fails on %s\n", path);
        }
        assert(result.collect.ran && result.collect.status == SOLVER_SOLVED);
        check_replay(&level, &result.collect.plan);
        assert(plan_mask(&result.collect.plan) == (1u << level.collectible_count) - 1u);
    }
    solver_result_free(&result);
}

static void test_real_levels_replay(void)
{
    WorldInfo worlds[WORLD_MAX];
    int count = worlds_load(worlds, WORLD_MAX, "levels/worlds.txt");

    for (int w = 0; w < count; w++) {
        char path[WORLD_PATH_MAX];
        Level map;

        world_level_path(&worlds[w], WORLD_MAP, path, sizeof(path));
        assert(level_load(&map, path));
        check_real_level(path, true);
        for (int i = 0; i < map.entrance_count; i++) {
            world_level_path(&worlds[w], i, path, sizeof(path));
            check_real_level(path, false);
        }
    }
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    test_rules();
    test_crate_details();
    test_lotus();
    test_deadlocks();
    test_search_counts_and_limits();
    test_invalid_levels();
    test_real_levels_replay();
    printf("solver tests OK\n");
    return 0;
}
