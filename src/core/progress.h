#ifndef PROGRESS_H
#define PROGRESS_H

#include <stdbool.h>
#include "world/level.h"

#define WORLD_MAX 8

typedef struct {
    int version;
    int world;
    bool completed[WORLD_MAX][LEVEL_MAX_ENTRANCES];
    int seeds;
    int collectibles;
    unsigned int collected[WORLD_MAX][LEVEL_MAX_ENTRANCES];
    bool challenge[WORLD_MAX][LEVEL_MAX_ENTRANCES];       /* version 4: bonus challenge done */
    unsigned char petal_best[WORLD_MAX][LEVEL_MAX_ENTRANCES];
    int petals;                                           /* sum of petal_best */
} Progress;

void progress_load(Progress *progress);

/* Decodes a save file image (any known version); a bad or missing one gives a new game. */
void progress_from_data(Progress *progress, const unsigned char *data, int size);

void progress_save(const Progress *progress);

bool progress_is_new(const Progress *progress);

void progress_reset(Progress *progress);

void progress_complete_level(Progress *progress, int world, int level);

bool progress_has_collectible(const Progress *progress, int world, int level, int index);

void progress_collect(Progress *progress, int world, int level, int index);

/* Keeps the best petal count of a level and updates the total (never decreases). */
void progress_set_petals(Progress *progress, int world, int level, int count);

void progress_complete_challenge(Progress *progress, int world, int level);

#endif
