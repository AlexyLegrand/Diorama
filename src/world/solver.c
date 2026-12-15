#include "world/solver.h"
#include "world/movement.h"
#include "world/platform.h"
#include "world/switches.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* To add a persistent mechanic: add its field to State (zero-filled, so memcmp is the identity),
 * update it in expand(), rebuild it in build_level(). To add an action: a new SolverActionKind plus a
 * branch in expand(). */

static const char *const DIRECTION_NAMES[4] = { "NORTH", "EAST", "SOUTH", "WEST" };
static const char *const ACTION_NAMES[SOLVER_ACTION_COUNT] = {
    "WALK", "STAIRS_UP", "STAIRS_DOWN", "LADDER_UP", "LADDER_DOWN", "PUSH", "SLIDE", "CRANK"
};
static const char *const STATUS_NAMES[4] = { "SOLVED", "UNSOLVABLE", "INCOMPLETE", "INVALID_LEVEL" };
static const char *const LIMIT_NAMES[5] = { "none", "max_states", "max_time", "memory", "platform_configs" };

#define TIME_CHECK_MASK 255

typedef struct {
    uint8_t x, y, z;
    uint8_t platform;                    /* index into Search.configs */
    uint8_t crate_count;
    uint16_t crates[SOLVER_MAX_CRATES];  /* packed cells, ascending */
    uint32_t lotus_mask;                 /* only tracked by the collectibles search */
} State;

typedef struct {
    int32_t parent;
    int32_t depth;
    uint32_t gained;
    uint16_t crate_from;
    uint16_t crate_to;
    uint8_t kind;
    uint8_t dir;
    uint8_t win;
} Node;

typedef struct {
    int count;
    uint16_t cells[PLATFORM_MAX_CELLS];
} PlatformConfig;

typedef struct {
    const SolverOptions *options;
    bool track_lotus;
    int max_states;
    Level base;     /* the level without crates and (movable) platform cells */
    State *states;
    Node *nodes;
    int32_t *edges; /* 4 per state: child index or -1 */
    int count;
    int capacity;
    int32_t *table; /* open addressing, index + 1, 0 = empty */
    size_t table_size;
    PlatformConfig configs[SOLVER_MAX_PLATFORM_CONFIGS];
    int config_count;
    SolverLimit limit;
    clock_t started;
    /* filled while searching */
    int first_win;
    int win_cost_by_lotus[LEVEL_MAX_COLLECTIBLES];
    int first_full_win;
    uint32_t full_mask;
    int lotus_cost[LEVEL_MAX_COLLECTIBLES];
    bool reached[LEVEL_MAX_HEIGHT][LEVEL_MAX_WIDTH][LEVEL_MAX_DEPTH];
    int expanded;
    long examined;
    long valid;
    const Level *source;
} Search;

static uint16_t pack(int x, int y, int z)
{
    return (uint16_t)((y * LEVEL_MAX_WIDTH + x) * LEVEL_MAX_DEPTH + z);
}

static GridPos unpack(uint16_t cell)
{
    GridPos pos;

    pos.z = cell % LEVEL_MAX_DEPTH;
    pos.x = (cell / LEVEL_MAX_DEPTH) % LEVEL_MAX_WIDTH;
    pos.y = cell / (LEVEL_MAX_DEPTH * LEVEL_MAX_WIDTH);
    return pos;
}

const char *solver_status_name(SolverStatus status)
{
    return STATUS_NAMES[status];
}

const char *solver_limit_name(SolverLimit limit)
{
    return LIMIT_NAMES[limit];
}

const char *solver_action_name(SolverActionKind kind)
{
    return ACTION_NAMES[kind];
}

const char *solver_direction_name(Direction dir)
{
    return DIRECTION_NAMES[dir];
}

static void add_warning(SolverResult *result, const char *text)
{
    if (result->warning_count < SOLVER_MAX_WARNINGS) {
        snprintf(result->warnings[result->warning_count++], SOLVER_MESSAGE_MAX, "%s", text);
    }
}

/* ---- state storage ---- */

static size_t hash_state(const State *s)
{
    const unsigned char *bytes = (const unsigned char *)s;
    uint64_t h = 1469598103934665603ull;

    for (size_t i = 0; i < sizeof(*s); i++) {
        h = (h ^ bytes[i]) * 1099511628211ull;
    }
    return (size_t)(h ^ (h >> 29));
}

static bool table_rehash(Search *se, size_t size)
{
    int32_t *table = calloc(size, sizeof(int32_t));

    if (table == NULL) {
        return false;
    }
    for (int i = 0; i < se->count; i++) {
        size_t slot = hash_state(&se->states[i]) & (size - 1);
        while (table[slot] != 0) {
            slot = (slot + 1) & (size - 1);
        }
        table[slot] = i + 1;
    }
    free(se->table);
    se->table = table;
    se->table_size = size;
    return true;
}

static bool grow(Search *se)
{
    int capacity = (se->capacity > 0) ? se->capacity * 2 : 1024;
    State *states;
    Node *nodes;
    int32_t *edges;

    if (capacity > se->max_states) {
        capacity = se->max_states;
    }
    states = realloc(se->states, sizeof(State) * (size_t)capacity);
    if (states != NULL) {
        se->states = states;
    }
    nodes = (states != NULL) ? realloc(se->nodes, sizeof(Node) * (size_t)capacity) : NULL;
    if (nodes != NULL) {
        se->nodes = nodes;
    }
    edges = (nodes != NULL) ? realloc(se->edges, sizeof(int32_t) * 4 * (size_t)capacity) : NULL;
    if (edges == NULL) {
        return false;
    }
    se->edges = edges;
    se->capacity = capacity;
    return true;
}

/* Returns the index of s, adding it as a new node when unseen; -1 when a limit stops the search. */
static int intern_state(Search *se, const State *s, const Node *node, bool *is_new)
{
    size_t slot = hash_state(s) & (se->table_size - 1);

    *is_new = false;
    while (se->table[slot] != 0) {
        if (memcmp(&se->states[se->table[slot] - 1], s, sizeof(*s)) == 0) {
            return se->table[slot] - 1;
        }
        slot = (slot + 1) & (se->table_size - 1);
    }
    if (se->count >= se->max_states) {
        se->limit = SOLVER_LIMIT_MAX_STATES;
        return -1;
    }
    if (se->count >= se->capacity && !grow(se)) {
        se->limit = SOLVER_LIMIT_MEMORY;
        return -1;
    }
    if ((size_t)(se->count + 1) * 2 > se->table_size) {
        if (!table_rehash(se, se->table_size * 2)) {
            se->limit = SOLVER_LIMIT_MEMORY;
            return -1;
        }
        slot = hash_state(s) & (se->table_size - 1);
        while (se->table[slot] != 0) {
            slot = (slot + 1) & (se->table_size - 1);
        }
    }
    se->states[se->count] = *s;
    se->nodes[se->count] = *node;
    for (int d = 0; d < 4; d++) {
        se->edges[se->count * 4 + d] = -1;
    }
    se->table[slot] = se->count + 1;
    *is_new = true;
    return se->count++;
}

/* ---- level <-> state ---- */

static void sort_crates(State *s)
{
    for (int i = 1; i < s->crate_count; i++) {
        uint16_t key = s->crates[i];
        int j = i - 1;
        while (j >= 0 && s->crates[j] > key) {
            s->crates[j + 1] = s->crates[j];
            j--;
        }
        s->crates[j + 1] = key;
    }
}

static void build_level(const Search *se, const State *s, Level *level)
{
    const PlatformConfig *config = &se->configs[s->platform];

    *level = se->base;
    for (int i = 0; i < s->crate_count; i++) {
        GridPos c = unpack(s->crates[i]);
        level->cells[c.y][c.x][c.z] = (Cell){ BLOCK_CRATE, DIR_NORTH };
    }
    for (int i = 0; i < config->count; i++) {
        GridPos c = unpack(config->cells[i]);
        level->cells[c.y][c.x][c.z] = (Cell){ BLOCK_PLATFORM, DIR_NORTH };
    }
    /* Plates and toggle blocks are a pure function of the positions: nothing extra in the state. */
    switches_apply(level, (GridPos){ s->x, s->y, s->z }, NULL, 0);
}

static void scan_platform(const Level *level, PlatformConfig *config)
{
    config->count = 0;
    for (int y = 0; y < level->height; y++) {
        for (int x = 0; x < level->width; x++) {
            for (int z = 0; z < level->depth; z++) {
                if (level->cells[y][x][z].type == BLOCK_PLATFORM && config->count < PLATFORM_MAX_CELLS) {
                    config->cells[config->count++] = pack(x, y, z);
                }
            }
        }
    }
}

/* Index of the platform configuration, adding it when new; -1 when the table is full. */
static int intern_config(Search *se, const PlatformConfig *config)
{
    for (int i = 0; i < se->config_count; i++) {
        if (se->configs[i].count == config->count
            && memcmp(se->configs[i].cells, config->cells, sizeof(uint16_t) * (size_t)config->count) == 0) {
            return i;
        }
    }
    if (se->config_count >= SOLVER_MAX_PLATFORM_CONFIGS) {
        return -1;
    }
    se->configs[se->config_count] = *config;
    return se->config_count++;
}

static uint32_t lotus_at(const Level *level, int x, int y, int z)
{
    uint32_t mask = 0;

    for (int i = 0; i < level->collectible_count; i++) {
        GridPos c = level->collectibles[i];
        if (c.x == x && c.y == y && c.z == z) {
            mask |= 1u << i;
        }
    }
    return mask;
}

static SolverActionKind classify(const MovePath *path, int y)
{
    bool climbs = false;

    if (path->push) {
        return SOLVER_ACTION_PUSH;
    }
    if (path->slide) {
        return SOLVER_ACTION_SLIDE;
    }
    for (int i = 0; i < path->count; i++) {
        climbs = climbs || path->points[i].climbing;
    }
    if (path->end_y > y) {
        return climbs ? SOLVER_ACTION_LADDER_UP : SOLVER_ACTION_STAIRS_UP;
    }
    if (path->end_y < y) {
        return climbs ? SOLVER_ACTION_LADDER_DOWN : SOLVER_ACTION_STAIRS_DOWN;
    }
    return SOLVER_ACTION_WALK;
}

/* Lotus picked up by a move: the end cell, and every cell crossed during a slide (game.c: collect_under_player). */
static uint32_t move_lotus(Search *se, const Level *level, const State *s, const MovePath *path)
{
    uint32_t gained = 0;
    int dx = (path->end_x > s->x) - (path->end_x < s->x);
    int dz = (path->end_z > s->z) - (path->end_z < s->z);
    int x = s->x;
    int z = s->z;

    if (path->slide) {
        while (x != path->end_x || z != path->end_z) {
            x += dx;
            z += dz;
            se->reached[s->y][x][z] = true;
            gained |= lotus_at(level, x, s->y, z);
        }
    }
    se->reached[path->end_y][path->end_x][path->end_z] = true;
    return gained | lotus_at(level, path->end_x, path->end_y, path->end_z);
}

static void note_lotus_cost(Search *se, uint32_t gained, int depth)
{
    for (int i = 0; i < LEVEL_MAX_COLLECTIBLES; i++) {
        if (((gained >> i) & 1u) && se->lotus_cost[i] < 0) {
            se->lotus_cost[i] = depth;
        }
    }
}

static void note_win(Search *se, int index, const State *s, int depth)
{
    if (se->first_win < 0) {
        se->first_win = index;
    }
    if (!se->track_lotus) {
        return;
    }
    for (int i = 0; i < LEVEL_MAX_COLLECTIBLES; i++) {
        if (((s->lotus_mask >> i) & 1u) && se->win_cost_by_lotus[i] < 0) {
            se->win_cost_by_lotus[i] = depth;
        }
    }
    if (se->first_full_win < 0 && s->lotus_mask == se->full_mask) {
        se->first_full_win = index;
    }
}

static bool collect_search_done(const Search *se)
{
    if (!se->track_lotus || se->first_full_win < 0) {
        return false;
    }
    for (int i = 0; i < se->source->collectible_count; i++) {
        if (se->win_cost_by_lotus[i] < 0) {
            return false;
        }
    }
    return true;
}

/* Tries one direction from state index `from`; adds the child state when the action is legal. */
static void try_direction(Search *se, int from, const Level *level, Direction dir)
{
    State s = se->states[from];
    State child = s;
    Node node = { from, se->nodes[from].depth + 1, 0, 0, 0, 0, (uint8_t)dir, 0 };
    MovePath path;
    bool win = false;
    bool is_new;
    int index;

    se->examined++;
    if (movement_plan(level, s.x, s.y, s.z, dir, &path)) {
        node.kind = (uint8_t)classify(&path, s.y);
        node.gained = move_lotus(se, level, &s, &path);
        child.x = (uint8_t)path.end_x;
        child.y = (uint8_t)path.end_y;
        child.z = (uint8_t)path.end_z;
        win = level->cells[path.end_y][path.end_x][path.end_z].type == BLOCK_STAR;
        if (path.push) {
            uint16_t crate_from = pack(path.crate_from.x, path.crate_from.y, path.crate_from.z);
            node.crate_from = crate_from;
            node.crate_to = pack(path.crate_to.x, path.crate_to.y, path.crate_to.z);
            for (int i = 0; i < child.crate_count; i++) {
                if (child.crates[i] == crate_from) {
                    child.crates[i] = node.crate_to;
                }
            }
            sort_crates(&child);
        }
    } else if (movement_facing_crank(level, s.x, s.y, s.z, dir)) {
        Level next = *level;
        PlatformMove move;
        PlatformConfig config;
        int config_index;

        if (!platform_rotate(&next, (GridPos){ s.x, s.y, s.z }, &move)) {
            return;
        }
        scan_platform(&next, &config);
        config_index = intern_config(se, &config);
        if (config_index < 0) {
            se->limit = SOLVER_LIMIT_PLATFORM_CONFIGS;
            return;
        }
        child.platform = (uint8_t)config_index;
        node.kind = SOLVER_ACTION_CRANK;
    } else {
        return;
    }
    se->valid++;
    note_lotus_cost(se, node.gained, node.depth);
    if (se->track_lotus) {
        child.lotus_mask |= node.gained;
    }
    node.win = win;
    index = intern_state(se, &child, &node, &is_new);
    if (index < 0) {
        return;
    }
    se->edges[from * 4 + (int)dir] = index;
    if (is_new && win) {
        note_win(se, index, &child, node.depth);
    }
}

static void expand(Search *se, int index)
{
    Level level;

    build_level(se, &se->states[index], &level);
    se->expanded++;
    for (int d = 0; d < 4 && se->limit == SOLVER_LIMIT_NONE; d++) {
        try_direction(se, index, &level, (Direction)d);
    }
}

static bool out_of_time(const Search *se)
{
    return se->options->max_seconds > 0.0
           && (double)(clock() - se->started) / CLOCKS_PER_SEC > se->options->max_seconds;
}

static void free_search(Search *se)
{
    free(se->states);
    free(se->nodes);
    free(se->edges);
    free(se->table);
}

/* Builds the search from the level; false when it does not fit the solver (message in `error`). */
static bool init_search(Search *se, const Level *level, const SolverOptions *options, bool track, char *error)
{
    State first;
    Node root = { -1, 0, 0, 0, 0, 0, 0, 0 };
    PlatformConfig config;
    bool is_new;

    memset(se, 0, sizeof(*se));
    memset(&first, 0, sizeof(first));
    se->options = options;
    se->track_lotus = track;
    se->source = level;
    se->max_states = (options->max_states > 0) ? options->max_states : SOLVER_DEFAULT_MAX_STATES;
    se->first_win = -1;
    se->first_full_win = -1;
    se->full_mask = (level->collectible_count >= 32) ? 0xFFFFFFFFu : ((1u << level->collectible_count) - 1u);
    for (int i = 0; i < LEVEL_MAX_COLLECTIBLES; i++) {
        se->win_cost_by_lotus[i] = -1;
        se->lotus_cost[i] = -1;
    }
    se->base = *level;
    for (int y = 0; y < level->height; y++) {
        for (int x = 0; x < level->width; x++) {
            for (int z = 0; z < level->depth; z++) {
                BlockType type = level->cells[y][x][z].type;
                if (type == BLOCK_CRATE) {
                    if (first.crate_count >= SOLVER_MAX_CRATES) {
                        snprintf(error, SOLVER_MESSAGE_MAX, "solver limit: more than %d crates", SOLVER_MAX_CRATES);
                        return false;
                    }
                    first.crates[first.crate_count++] = pack(x, y, z);
                    se->base.cells[y][x][z] = (Cell){ BLOCK_EMPTY, DIR_NORTH };
                }
            }
        }
    }
    scan_platform(&se->base, &config);
    for (int y = 0, total = 0; y < level->height; y++) {  /* more than PLATFORM_MAX_CELLS never turns in the game */
        for (int x = 0; x < level->width; x++) {
            for (int z = 0; z < level->depth; z++) {
                total += level->cells[y][x][z].type == BLOCK_PLATFORM;
            }
        }
        if (total > PLATFORM_MAX_CELLS && y == level->height - 1) {
            config.count = 0;
        }
    }
    for (int i = 0; i < config.count; i++) {
        GridPos c = unpack(config.cells[i]);
        se->base.cells[c.y][c.x][c.z] = (Cell){ BLOCK_EMPTY, DIR_NORTH };
    }
    intern_config(se, &config);
    first.x = (uint8_t)level->start_x;
    first.y = (uint8_t)level->start_y;
    first.z = (uint8_t)level->start_z;
    if (!table_rehash(se, 1024)) {
        snprintf(error, SOLVER_MESSAGE_MAX, "out of memory");
        return false;
    }
    se->reached[first.y][first.x][first.z] = true;
    first.lotus_mask = track ? lotus_at(level, first.x, first.y, first.z) : 0u;
    note_lotus_cost(se, lotus_at(level, first.x, first.y, first.z), 0);
    if (intern_state(se, &first, &root, &is_new) < 0) {
        snprintf(error, SOLVER_MESSAGE_MAX, "out of memory");
        return false;
    }
    if (level->cells[first.y][first.x][first.z].type == BLOCK_STAR) {
        se->nodes[0].win = 1;
        note_win(se, 0, &first, 0);
    }
    return true;
}

static void run_search(Search *se)
{
    se->started = clock();
    for (int head = 0; head < se->count && se->limit == SOLVER_LIMIT_NONE; head++) {
        if (se->nodes[head].win) {
            continue;  /* standing on the golden seed ends the level */
        }
        if ((head & TIME_CHECK_MASK) == 0 && out_of_time(se)) {
            se->limit = SOLVER_LIMIT_MAX_TIME;
            break;
        }
        expand(se, head);
        if (collect_search_done(se)) {
            break;
        }
    }
}

/* ---- results ---- */

static bool plan_from(const Search *se, int index, SolverPlan *plan)
{
    int length = se->nodes[index].depth;
    int cursor = index;

    plan->count = length;
    plan->items = (length > 0) ? calloc((size_t)length, sizeof(SolverAction)) : NULL;
    if (length > 0 && plan->items == NULL) {
        plan->count = 0;
        return false;
    }
    for (int i = length - 1; i >= 0; i--) {
        const Node *node = &se->nodes[cursor];
        const State *to = &se->states[cursor];
        const State *from = &se->states[node->parent];
        SolverAction *action = &plan->items[i];

        action->kind = (SolverActionKind)node->kind;
        action->dir = (Direction)node->dir;
        action->from = (GridPos){ from->x, from->y, from->z };
        action->to = (GridPos){ to->x, to->y, to->z };
        action->lotus_gained = node->gained;
        {
            Level after;
            build_level(se, to, &after);
            action->pressed = switches_pressed(&after, action->to);
        }
        if (node->kind == SOLVER_ACTION_PUSH) {
            action->crate_from = unpack(node->crate_from);
            action->crate_to = unpack(node->crate_to);
        }
        cursor = node->parent;
    }
    return true;
}

static void analyze_deadlocks(const Search *se, SolverDeadlocks *out)
{
    int n = se->count;
    int32_t *offset = calloc((size_t)n + 1, sizeof(int32_t));
    int32_t *reverse = malloc(sizeof(int32_t) * 4 * (size_t)n);
    int32_t *queue = malloc(sizeof(int32_t) * (size_t)n);
    uint8_t *can_win = calloc((size_t)n, 1);
    uint8_t *can_return = calloc((size_t)n, 1);
    int first_dead = -1;

    if (offset == NULL || reverse == NULL || queue == NULL || can_win == NULL || can_return == NULL) {
        goto done;
    }
    for (int i = 0; i < 4 * n; i++) {
        if (se->edges[i] >= 0) {
            offset[se->edges[i] + 1]++;
        }
    }
    for (int i = 0; i < n; i++) {
        offset[i + 1] += offset[i];
    }
    {
        int32_t *fill = malloc(sizeof(int32_t) * (size_t)n);
        if (fill == NULL) {
            goto done;
        }
        memcpy(fill, offset, sizeof(int32_t) * (size_t)n);
        for (int i = 0; i < 4 * n; i++) {
            if (se->edges[i] >= 0) {
                reverse[fill[se->edges[i]]++] = i / 4;
            }
        }
        free(fill);
    }
    for (int pass = 0; pass < 2; pass++) {  /* pass 0: who can still win; pass 1: who can still return to the start */
        uint8_t *seen = (pass == 0) ? can_win : can_return;
        int head = 0;
        int tail = 0;

        for (int i = 0; i < n; i++) {
            if ((pass == 0 && se->nodes[i].win) || (pass == 1 && i == 0)) {
                seen[i] = 1;
                queue[tail++] = i;
            }
        }
        while (head < tail) {
            int node = queue[head++];
            for (int k = offset[node]; k < offset[node + 1]; k++) {
                if (!seen[reverse[k]]) {
                    seen[reverse[k]] = 1;
                    queue[tail++] = reverse[k];
                }
            }
        }
    }
    for (int i = 0; i < n; i++) {
        bool moves = false;
        for (int d = 0; d < 4; d++) {
            int child = se->edges[i * 4 + d];
            moves = moves || child >= 0;
            if (child >= 0 && can_win[i] && !can_win[child]) {
                out->dead_entries++;
            }
        }
        if (!can_win[i]) {
            out->dead_states++;
            out->dead_without_moves += moves ? 0 : 1;
            first_dead = (first_dead < 0) ? i : first_dead;
        } else if (!can_return[i] && !se->nodes[i].win) {
            out->one_way_states++;
        }
    }
    out->analyzed = true;
    if (first_dead >= 0) {
        plan_from(se, first_dead, &out->example);
    }
done:
    free(offset);
    free(reverse);
    free(queue);
    free(can_win);
    free(can_return);
}

static void fill_basic(Search *se, const Level *level, SolverResult *result)
{
    result->states_visited = se->count;
    result->states_expanded = se->expanded;
    result->transitions_examined = se->examined;
    result->transitions_valid = se->valid;
    result->limit = se->limit;
    result->search_complete = se->limit == SOLVER_LIMIT_NONE;
    memcpy(result->reached, se->reached, sizeof(result->reached));
    result->lotus_count = level->collectible_count;
    for (int i = 0; i < level->collectible_count; i++) {
        result->lotus[i].cost = se->lotus_cost[i];
        result->lotus[i].reachable = se->lotus_cost[i] >= 0;
        result->lotus[i].win_cost = -1;
    }
    result->optimal_cost = -1;
    if (se->first_win >= 0) {
        const State *w = &se->states[se->first_win];
        uint32_t on_path = 0;

        result->goal_reachable = true;
        result->goal = (GridPos){ w->x, w->y, w->z };
        result->optimal_cost = se->nodes[se->first_win].depth;
        plan_from(se, se->first_win, &result->solution);
        for (int i = 0; i < result->solution.count; i++) {
            on_path |= result->solution.items[i].lotus_gained;
        }
        on_path |= lotus_at(level, level->start_x, level->start_y, level->start_z);
        for (int i = 0; i < level->collectible_count; i++) {
            result->lotus[i].on_solution = (on_path >> i) & 1u;
        }
        result->status = SOLVER_SOLVED;
    } else {
        result->status = result->search_complete ? SOLVER_UNSOLVABLE : SOLVER_INCOMPLETE;
    }
    if (result->search_complete && result->goal_reachable) {
        analyze_deadlocks(se, &result->deadlocks);
    }
}

static void fill_collect(Search *se, const Level *level, SolverResult *result)
{
    SolverCollect *collect = &result->collect;

    collect->ran = true;
    collect->states_visited = se->count;
    collect->limit = se->limit;
    collect->cost = -1;
    for (int i = 0; i < level->collectible_count; i++) {
        result->lotus[i].win_cost = se->win_cost_by_lotus[i];
    }
    if (se->first_full_win >= 0) {
        collect->status = SOLVER_SOLVED;
        collect->cost = se->nodes[se->first_full_win].depth;
        plan_from(se, se->first_full_win, &collect->plan);
    } else {
        collect->status = (se->limit == SOLVER_LIMIT_NONE) ? SOLVER_UNSOLVABLE : SOLVER_INCOMPLETE;
    }
}

static bool validate(const Level *level, SolverResult *result)
{
    int stars = 0;

    for (int y = 0; y < level->height; y++) {
        for (int x = 0; x < level->width; x++) {
            for (int z = 0; z < level->depth; z++) {
                stars += level->cells[y][x][z].type == BLOCK_STAR;
            }
        }
    }
    result->goal_exists = stars > 0;
    if (level->width <= 0 || level->height <= 0 || level->depth <= 0) {
        snprintf(result->error, SOLVER_MESSAGE_MAX, "empty level");
        return false;
    }
    if (!movement_can_stand(level, level->start_x, level->start_y, level->start_z)) {
        add_warning(result, "START_NOT_STANDABLE: Sprout's start cell has no walkable floor");
    }
    if (stars == 0) {
        add_warning(result, "NO_GOAL: no golden seed in the level (a world map?)");
    } else if (stars > 1) {
        add_warning(result, "MULTIPLE_GOALS: several golden seeds, the first one reached wins");
    }
    if (level->enemy_count > 0) {
        add_warning(result, "ENEMIES_IGNORED: Burrs are not modelled; the designer guarantees a no-hit route");
    }
    return true;
}

void solver_run(const Level *level, const SolverOptions *options, SolverResult *result)
{
    Search search;
    char error[SOLVER_MESSAGE_MAX] = "";
    clock_t begin = clock();

    memset(result, 0, sizeof(*result));
    result->optimal_cost = -1;
    result->collect.cost = -1;
    if (!validate(level, result)) {
        result->status = SOLVER_INVALID_LEVEL;
        return;
    }
    if (!init_search(&search, level, options, false, error)) {
        result->status = SOLVER_INVALID_LEVEL;
        snprintf(result->error, SOLVER_MESSAGE_MAX, "%s", error);
        free_search(&search);
        return;
    }
    run_search(&search);
    fill_basic(&search, level, result);
    free_search(&search);
    if (options->collectibles && level->collectible_count > 0 && result->goal_reachable
        && init_search(&search, level, options, true, error)) {
        run_search(&search);
        fill_collect(&search, level, result);
        free_search(&search);
    }
    result->search_ms = 1000.0 * (double)(clock() - begin) / CLOCKS_PER_SEC;
}

void solver_result_free(SolverResult *result)
{
    free(result->solution.items);
    free(result->collect.plan.items);
    free(result->deadlocks.example.items);
    memset(result, 0, sizeof(*result));
}
