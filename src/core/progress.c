#include <stddef.h>
#include <string.h>
#include "raylib.h"
#include "core/settings.h"
#include "core/progress.h"

static const char *PROGRESS_PATH = "progress.dat";
static const int PROGRESS_VERSION = 4;
static const int PROGRESS_VERSION_NO_CHALLENGES = 3;
static const int PROGRESS_VERSION_NO_COUNTERS = 1;
static const int PROGRESS_VERSION_NO_COLLECTED = 2;

typedef struct {
    int version;
    int world;
    bool completed[WORLD_MAX][LEVEL_MAX_ENTRANCES];
} ProgressNoCounters;

typedef struct {
    int version;
    int world;
    bool completed[WORLD_MAX][LEVEL_MAX_ENTRANCES];
    int seeds;
    int collectibles;
} ProgressNoCollected;

static bool is_valid(const Progress *p)
{
    const unsigned char *bytes = (const unsigned char *)p->completed;

    if (p->version != PROGRESS_VERSION || p->world < 0 || p->world >= WORLD_MAX
        || p->seeds < 0 || p->collectibles < 0) {
        return false;
    }
    for (size_t i = 0; i < sizeof(p->completed); i++) {
        if (bytes[i] > 1) {
            return false;
        }
    }
    return true;
}

void progress_reset(Progress *progress)
{
    memset(progress, 0, sizeof(*progress));
    progress->version = PROGRESS_VERSION;
}

static int count_completed(const Progress *progress)
{
    int count = 0;

    for (int w = 0; w < WORLD_MAX; w++) {
        for (int i = 0; i < LEVEL_MAX_ENTRANCES; i++) {
            count += progress->completed[w][i] ? 1 : 0;
        }
    }
    return count;
}

void progress_from_data(Progress *progress, const unsigned char *data, int size)
{
    progress_reset(progress);
    bool no_counters = data != NULL && size == (int)sizeof(ProgressNoCounters)
        && ((const ProgressNoCounters *)data)->version == PROGRESS_VERSION_NO_COUNTERS;
    bool no_collected = data != NULL && size == (int)sizeof(ProgressNoCollected)
        && ((const ProgressNoCollected *)data)->version == PROGRESS_VERSION_NO_COLLECTED;
    size_t v3_size = offsetof(Progress, challenge); /* version 4 only appended fields */
    bool no_challenges = data != NULL && size == (int)v3_size
        && ((const ProgressNoCounters *)data)->version == PROGRESS_VERSION_NO_CHALLENGES;
    if (no_counters || no_collected || no_challenges) {
        Progress migrated = *progress;
        memcpy(&migrated, data, no_counters ? sizeof(ProgressNoCounters) : (no_collected ? sizeof(ProgressNoCollected) : v3_size));
        migrated.version = PROGRESS_VERSION;
        if (no_counters) {
            migrated.seeds = count_completed(&migrated);
        }
        if (is_valid(&migrated)) {
            *progress = migrated;
        }
    } else if (data != NULL && size == (int)sizeof(Progress) && is_valid((const Progress *)data)) {
        memcpy(progress, data, sizeof(Progress));
    } else if (data != NULL) {
        TraceLog(LOG_WARNING, "PROGRESS: %s is invalid, starting a new game", PROGRESS_PATH);
    }
}

void progress_load(Progress *progress)
{
    int size = 0;
    unsigned char *data = !settings_is_ephemeral() && FileExists(PROGRESS_PATH) ? LoadFileData(PROGRESS_PATH, &size) : NULL;

    progress_from_data(progress, data, size);
    UnloadFileData(data);
}

void progress_save(const Progress *progress)
{
    if (settings_is_ephemeral()) {
        return;
    }
    if (!SaveFileData(PROGRESS_PATH, (void *)progress, sizeof(Progress))) {
        TraceLog(LOG_WARNING, "PROGRESS: could not save %s", PROGRESS_PATH);
    }
}

bool progress_is_new(const Progress *progress)
{
    for (int w = 0; w < WORLD_MAX; w++) {
        for (int i = 0; i < LEVEL_MAX_ENTRANCES; i++) {
            if (progress->completed[w][i]) {
                return false;
            }
        }
    }
    return true;
}

void progress_complete_level(Progress *progress, int world, int level)
{
    if (!progress->completed[world][level]) {
        progress->completed[world][level] = true;
        progress->seeds++;
    }
}

bool progress_has_collectible(const Progress *progress, int world, int level, int index)
{
    return (progress->collected[world][level] >> index) & 1u;
}

void progress_collect(Progress *progress, int world, int level, int index)
{
    if (!progress_has_collectible(progress, world, level, index)) {
        progress->collected[world][level] |= 1u << index;
        progress->collectibles++;
    }
}

void progress_set_petals(Progress *progress, int world, int level, int count)
{
    int capped = count > 255 ? 255 : count;
    int best = progress->petal_best[world][level];

    if (capped > best) {
        progress->petal_best[world][level] = (unsigned char)capped;
        progress->petals += capped - best;
    }
}

void progress_complete_challenge(Progress *progress, int world, int level)
{
    progress->challenge[world][level] = true;
}
