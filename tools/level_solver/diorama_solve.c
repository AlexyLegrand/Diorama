/* Command line front end of the level solver: prints one JSON object (schema in tools/level_solver/README.md). */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raylib.h"
#include "world/solver.h"

#define SCHEMA_VERSION 1
#define LOG_CAPTURE_MAX 512

static char log_capture[LOG_CAPTURE_MAX];

/* Keeps the last warning or error raylib logs (level_parse reports why a level is rejected). */
static void capture_log(int level, const char *text, va_list args)
{
    if (level >= LOG_WARNING) {
        vsnprintf(log_capture, sizeof(log_capture), text, args);
    }
}

static void json_string(const char *text)
{
    putchar('"');
    for (; *text != '\0'; text++) {
        if (*text == '"' || *text == '\\') {
            putchar('\\');
        }
        putchar(((unsigned char)*text < 32) ? ' ' : *text);
    }
    putchar('"');
}

static void json_pos(GridPos p)
{
    printf("[%d, %d, %d]", p.x, p.y, p.z);
}

static void json_mask(uint32_t mask)
{
    int n = 0;

    putchar('[');
    for (int i = 0; i < 32; i++) {
        if ((mask >> i) & 1u) {
            printf("%s%d", n++ ? ", " : "", i);
        }
    }
    putchar(']');
}

static void json_plan(const SolverPlan *plan, const char *indent)
{
    printf("[");
    for (int i = 0; i < plan->count; i++) {
        const SolverAction *a = &plan->items[i];
        printf("%s\n%s  {\"action\": \"%s\", \"direction\": \"%s\", \"from\": ", i ? "," : "", indent,
               solver_action_name(a->kind), solver_direction_name(a->dir));
        json_pos(a->from);
        printf(", \"to\": ");
        json_pos(a->to);
        if (a->kind == SOLVER_ACTION_PUSH) {
            printf(", \"crate_from\": ");
            json_pos(a->crate_from);
            printf(", \"crate_to\": ");
            json_pos(a->crate_to);
        }
        printf(", \"lotus_gained\": ");
        json_mask(a->lotus_gained);
        printf(", \"pressed\": %s}", a->pressed ? "true" : "false");
    }
    printf("%s%s]", plan->count ? "\n" : "", plan->count ? indent : "");
}

static void json_entrances(const Level *level, const SolverResult *r)
{
    printf("  \"entrances\": [");
    for (int i = 0; i < level->entrance_count; i++) {
        GridPos e = level->entrances[i];
        printf("%s{\"index\": %d, \"pos\": ", i ? ", " : "", i + 1);
        json_pos(e);
        printf(", \"reachable\": %s}", r->reached[e.y][e.x][e.z] ? "true" : "false");
    }
    printf("],\n");
    printf("  \"portals\": [");
    int n = 0;
    if (level->has_portal_prev) {
        printf("{\"which\": \"prev\", \"pos\": ");
        json_pos(level->portal_prev);
        printf(", \"reachable\": %s}", r->reached[level->portal_prev.y][level->portal_prev.x][level->portal_prev.z] ? "true" : "false");
        n++;
    }
    if (level->has_portal_next) {
        printf("%s{\"which\": \"next\", \"pos\": ", n ? ", " : "");
        json_pos(level->portal_next);
        printf(", \"reachable\": %s}", r->reached[level->portal_next.y][level->portal_next.x][level->portal_next.z] ? "true" : "false");
    }
    printf("],\n");
}

static void json_petals(const Level *level, const SolverResult *r)
{
    int reachable = 0;

    for (int i = 0; i < level->petal_count; i++) {
        GridPos p = level->petals[i];
        reachable += r->reached[p.y][p.x][p.z] ? 1 : 0;
    }
    printf("{\"total\": %d, \"reachable\": %d, \"unreachable\": [", level->petal_count, reachable);
    for (int i = 0, n = 0; i < level->petal_count; i++) {
        GridPos p = level->petals[i];
        if (!r->reached[p.y][p.x][p.z]) {
            printf("%s", n++ ? ", " : "");
            json_pos(p);
        }
    }
    printf("]}");
}

/* Bonus challenge of a level_N.txt, read from challenges.txt in the same folder (same syntax as src/game/world.c). */
static void json_challenge(const char *path)
{
    char file[512], word[32] = "";
    const char *slash = strrchr(path, '/');
    int level_number = 0, line_value = 0, found = 0, value = 0;

    if (sscanf(slash != NULL ? slash + 1 : path, "level_%d.txt", &level_number) == 1) {
        snprintf(file, sizeof(file), "%.*schallenges.txt", slash != NULL ? (int)(slash - path) + 1 : 0, path);
        FILE *f = fopen(file, "r");
        char line[128];
        while (f != NULL && fgets(line, sizeof(line), f) != NULL) {
            int n, v = 0;
            char w[32];
            if (line[0] != '#' && (n = sscanf(line, "%d %31s %d", &line_value, w, &v)) >= 2 && line_value == level_number) {
                found = 1;
                value = n == 3 ? v : 0;
                snprintf(word, sizeof(word), "%s", w);
            }
        }
        if (f != NULL) {
            fclose(f);
        }
    }
    if (!found) {
        printf("null");
    } else if (value > 0) {
        printf("{\"type\": \"%s\", \"value\": %d}", word, value);
    } else {
        printf("{\"type\": \"%s\", \"value\": null}", word);
    }
}

static void json_report(const char *path, const Level *level, const SolverOptions *options, const SolverResult *r)
{
    printf("{\n  \"schema_version\": %d,\n  \"level\": ", SCHEMA_VERSION);
    json_string(path);
    printf(",\n  \"status\": \"%s\",\n  \"error\": ", solver_status_name(r->status));
    if (r->error[0] != '\0') {
        json_string(r->error);
    } else {
        printf("null");
    }
    printf(",\n  \"plates\": %d,\n  \"toggles\": %d,\n  \"enemies\": %d,\n  \"petals\": ", level->plate_count,
           level->toggle_count, level->enemy_count);
    json_petals(level, r);
    printf(",\n  \"challenge\": ");
    json_challenge(path);
    printf(",\n  \"size\": [%d, %d, %d],\n  \"start\": ", level->width, level->height, level->depth);
    json_pos((GridPos){ level->start_x, level->start_y, level->start_z });
    printf(",\n  \"limits\": {\"max_states\": %d, \"max_seconds\": %.3f},\n",
           options->max_states > 0 ? options->max_states : SOLVER_DEFAULT_MAX_STATES, options->max_seconds);
    printf("  \"goal_exists\": %s,\n  \"goal_reachable\": %s,\n", r->goal_exists ? "true" : "false",
           r->goal_reachable ? "true" : "false");
    printf("  \"goal\": ");
    if (r->goal_reachable) {
        json_pos(r->goal);
    } else {
        printf("null");
    }
    printf(",\n  \"optimal_cost\": ");
    if (r->optimal_cost >= 0) {
        printf("%d", r->optimal_cost);
    } else {
        printf("null");
    }
    printf(",\n  \"solution\": ");
    json_plan(&r->solution, "  ");
    printf(",\n  \"search\": {\"complete\": %s, \"limit\": \"%s\", \"states_visited\": %d, \"states_expanded\": %d, "
           "\"transitions_examined\": %ld, \"transitions_valid\": %ld, \"time_ms\": %.2f},\n",
           r->search_complete ? "true" : "false", solver_limit_name(r->limit), r->states_visited, r->states_expanded,
           r->transitions_examined, r->transitions_valid, r->search_ms);
    printf("  \"lotus\": [");
    for (int i = 0; i < r->lotus_count; i++) {
        printf("%s\n    {\"index\": %d, \"pos\": ", i ? "," : "", i);
        json_pos(level->collectibles[i]);
        printf(", \"reachable\": %s, \"cost\": %d, \"on_solution\": %s, \"win_cost\": %d}",
               r->lotus[i].reachable ? "true" : "false", r->lotus[i].cost, r->lotus[i].on_solution ? "true" : "false",
               r->lotus[i].win_cost);
    }
    printf("%s],\n", r->lotus_count ? "\n  " : "");
    printf("  \"collect_all\": ");
    if (r->collect.ran) {
        printf("{\"status\": \"%s\", \"limit\": \"%s\", \"states_visited\": %d, \"cost\": %d, \"solution\": ",
               solver_status_name(r->collect.status), solver_limit_name(r->collect.limit), r->collect.states_visited,
               r->collect.cost);
        json_plan(&r->collect.plan, "  ");
        printf("}");
    } else {
        printf("null");
    }
    printf(",\n  \"deadlocks\": ");
    if (r->deadlocks.analyzed) {
        printf("{\"dead_states\": %d, \"dead_without_moves\": %d, \"dead_entries\": %d, \"one_way_states\": %d, "
               "\"example\": ",
               r->deadlocks.dead_states, r->deadlocks.dead_without_moves, r->deadlocks.dead_entries,
               r->deadlocks.one_way_states);
        json_plan(&r->deadlocks.example, "  ");
        printf("}");
    } else {
        printf("null");
    }
    printf(",\n");
    json_entrances(level, r);
    printf("  \"warnings\": [");
    for (int i = 0; i < r->warning_count; i++) {
        printf("%s", i ? ", " : "");
        json_string(r->warnings[i]);
    }
    printf("]\n}\n");
}

static void usage(void)
{
    fprintf(stderr, "usage: diorama_solve LEVEL.txt [--max-states N] [--max-seconds S] [--collectibles]\n");
}

int main(int argc, char **argv)
{
    SolverOptions options = { 0, 0.0, false };
    const char *path = NULL;
    Level level;
    SolverResult result;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--max-states") == 0 && i + 1 < argc) {
            options.max_states = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--max-seconds") == 0 && i + 1 < argc) {
            options.max_seconds = atof(argv[++i]);
        } else if (strcmp(argv[i], "--collectibles") == 0) {
            options.collectibles = true;
        } else if (argv[i][0] != '-' && path == NULL) {
            path = argv[i];
        } else {
            usage();
            return 2;
        }
    }
    if (path == NULL) {
        usage();
        return 2;
    }
    SetTraceLogCallback(capture_log);
    memset(&level, 0, sizeof(level));
    if (!level_load(&level, path)) {
        memset(&result, 0, sizeof(result));
        result.status = SOLVER_INVALID_LEVEL;
        result.optimal_cost = -1;
        result.collect.cost = -1;
        snprintf(result.error, SOLVER_MESSAGE_MAX, "%.*s", SOLVER_MESSAGE_MAX - 1,
                 log_capture[0] ? log_capture : "cannot read level file");
        json_report(path, &level, &options, &result);
        return 0;
    }
    solver_run(&level, &options, &result);
    json_report(path, &level, &options, &result);
    solver_result_free(&result);
    return 0;
}
