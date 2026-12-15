#ifndef WORLD_H
#define WORLD_H

#include <stddef.h>
#include <stdbool.h>
#include "core/i18n.h"
#include "world/level.h"

#define WORLD_DIR_MAX 32
#define WORLD_NAME_MAX 32
#define WORLD_PATH_MAX 96
#define WORLD_MAP (-1)

typedef struct {
    char dir[WORLD_DIR_MAX];
    char names[LANG_COUNT][WORLD_NAME_MAX];
} WorldInfo;

int worlds_load(WorldInfo worlds[], int max, const char *path);

const char *world_name(const WorldInfo *world);

void world_level_path(const WorldInfo *world, int level, char *out, size_t size);

typedef enum { CHALLENGE_NONE, CHALLENGE_PETALS, CHALLENGE_NOHIT, CHALLENGE_PUSHES, CHALLENGE_CRANKS, CHALLENGE_TIME } ChallengeType;

typedef struct {
    ChallengeType type;
    int value;
} Challenge;

/* Counters of one run, checked at victory. */
typedef struct {
    int petals;
    int petal_total;
    int hits;
    int pushes;
    int cranks;
    float seconds;
} RunStats;

/* Reads levels/<world>/challenges.txt ("LEVEL TYPE [N]", 1-based). Missing file = no challenges; false on a bad line. */
bool challenges_load(const WorldInfo *world, Challenge out[LEVEL_MAX_ENTRANCES]);

bool challenge_met(Challenge challenge, const RunStats *run);

const char *challenge_text(Challenge challenge);

#endif
