#ifndef SOLVER_H
#define SOLVER_H

/*
 * Level solver: exhaustive breadth-first search over the game's own rules.
 * Moves come from movement_plan, cranks from platform_rotate, so the solver cannot drift from the game.
 * Cost = number of grid actions (one walk step, stairs, ladder, push, slide or crank turn = 1).
 * Rules and their sources: docs/level_rules_spec.md. Output schema: tools/level_solver/README.md.
 */

#include <stdbool.h>
#include <stdint.h>
#include "world/level.h"

#define SOLVER_MAX_CRATES 12
#define SOLVER_MAX_PLATFORM_CONFIGS 64
#define SOLVER_DEFAULT_MAX_STATES 1000000
#define SOLVER_MAX_WARNINGS 8
#define SOLVER_MESSAGE_MAX 160

typedef enum {
    SOLVER_SOLVED,
    SOLVER_UNSOLVABLE,
    SOLVER_INCOMPLETE,
    SOLVER_INVALID_LEVEL
} SolverStatus;

typedef enum {
    SOLVER_LIMIT_NONE,
    SOLVER_LIMIT_MAX_STATES,
    SOLVER_LIMIT_MAX_TIME,
    SOLVER_LIMIT_MEMORY,
    SOLVER_LIMIT_PLATFORM_CONFIGS
} SolverLimit;

typedef enum {
    SOLVER_ACTION_WALK,
    SOLVER_ACTION_STAIRS_UP,
    SOLVER_ACTION_STAIRS_DOWN,
    SOLVER_ACTION_LADDER_UP,
    SOLVER_ACTION_LADDER_DOWN,
    SOLVER_ACTION_PUSH,
    SOLVER_ACTION_SLIDE,
    SOLVER_ACTION_CRANK,
    SOLVER_ACTION_COUNT
} SolverActionKind;

typedef struct {
    SolverActionKind kind;
    Direction dir;
    GridPos from;        /* Sprout before the action */
    GridPos to;          /* Sprout after the action (equal to from for a crank turn) */
    GridPos crate_from;  /* PUSH only */
    GridPos crate_to;    /* PUSH only: lower than crate_from.y when the crate falls, farther when it slides */
    uint32_t lotus_gained;  /* bit i: lotus i picked up during this action */
    bool pressed;        /* a pressure plate is pressed after the action */
} SolverAction;

typedef struct {
    SolverAction *items;
    int count;
} SolverPlan;

typedef struct {
    int max_states;       /* distinct states kept per search; <= 0 selects SOLVER_DEFAULT_MAX_STATES */
    double max_seconds;   /* CPU time budget per search; <= 0 means unlimited */
    bool collectibles;    /* also search with the lotus set in the state (collect-all analysis) */
} SolverOptions;

typedef struct {
    bool reachable;       /* some reachable state has Sprout on (or sliding across) the lotus */
    int cost;             /* fewest actions to pick it up; -1 when never reached */
    bool on_solution;     /* picked up along the optimal solution */
    int win_cost;         /* collectibles search: fewest actions to win having picked it up; -1 if none found */
} SolverLotus;

typedef struct {
    bool ran;
    SolverStatus status;  /* SOLVED: all lotus picked up and won; UNSOLVABLE: exhaustive, no such run */
    SolverLimit limit;
    int states_visited;
    int cost;             /* fewest actions to win with every lotus; -1 if none */
    SolverPlan plan;
} SolverCollect;

typedef struct {
    bool analyzed;        /* needs an exhaustive search and a reachable goal */
    int dead_states;      /* reachable states from which the golden seed can no longer be reached */
    int dead_without_moves;  /* subset of dead_states: no action possible at all */
    int dead_entries;     /* transitions from a live state into a dead one */
    int one_way_states;   /* live states from which the start can no longer be reached (safe, irreversible) */
    SolverPlan example;   /* shortest action sequence ending in a dead state; empty when dead_states == 0 */
} SolverDeadlocks;

typedef struct {
    SolverStatus status;
    char error[SOLVER_MESSAGE_MAX];   /* INVALID_LEVEL: why */
    char warnings[SOLVER_MAX_WARNINGS][SOLVER_MESSAGE_MAX];
    int warning_count;

    bool goal_exists;
    bool goal_reachable;
    GridPos goal;         /* the winning cell of the optimal solution */
    int optimal_cost;     /* -1 when no solution found */
    SolverPlan solution;

    int states_visited;       /* distinct states stored */
    int states_expanded;
    long transitions_examined;  /* (state, direction) pairs tried */
    long transitions_valid;     /* of those, legal actions */
    double search_ms;
    bool search_complete;     /* the whole reachable state space was explored */
    SolverLimit limit;

    bool reached[LEVEL_MAX_HEIGHT][LEVEL_MAX_WIDTH][LEVEL_MAX_DEPTH];  /* cells Sprout can end or slide through */
    int lotus_count;
    SolverLotus lotus[LEVEL_MAX_COLLECTIBLES];
    SolverCollect collect;
    SolverDeadlocks deadlocks;
} SolverResult;

/* Never fails on a bad level: the outcome is in result->status. Call solver_result_free afterwards. */
void solver_run(const Level *level, const SolverOptions *options, SolverResult *result);

void solver_result_free(SolverResult *result);

const char *solver_status_name(SolverStatus status);
const char *solver_limit_name(SolverLimit limit);
const char *solver_action_name(SolverActionKind kind);
const char *solver_direction_name(Direction dir);

#endif
