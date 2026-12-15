#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "game/world.h"
#include "core/settings.h"

#define WORLD_LINE_MAX 128
#define NAME_SEPARATOR '|'

static bool parse_world(const char *line, WorldInfo *world)
{
    char names[WORLD_LINE_MAX];

    if (sscanf(line, "%31s %127[^\r\n]", world->dir, names) != 2) {
        return false;
    }
    char *separator = strchr(names, NAME_SEPARATOR);
    if (separator != NULL) {
        *separator = '\0';
    }
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        const char *name = (lang == LANG_FR || separator == NULL) ? names : separator + 1;
        snprintf(world->names[lang], WORLD_NAME_MAX, "%.31s", name);
    }
    return true;
}

int worlds_load(WorldInfo worlds[], int max, const char *path)
{
    char *text = LoadFileText(path);
    int count = 0;
    int line_number = 0;

    if (text == NULL) {
        return 0;
    }
    for (char *line = text; line != NULL && *line != '\0'; ) {
        char *end = strchr(line, '\n');
        char buffer[WORLD_LINE_MAX];
        int length = (end != NULL) ? (int)(end - line) : (int)strlen(line);

        line_number++;
        snprintf(buffer, sizeof(buffer), "%.*s", length, line);
        line = (end != NULL) ? end + 1 : NULL;
        if (buffer[0] == '#' || buffer[strspn(buffer, " \t\r")] == '\0') {
            continue;
        }
        if (count >= max || !parse_world(buffer, &worlds[count])) {
            TraceLog(LOG_ERROR, "WORLDS: [%s] line %d: expected '<folder> <name>' (max %d worlds)",
                     path, line_number, max);
            UnloadFileText(text);
            return 0;
        }
        count++;
    }
    UnloadFileText(text);
    return count;
}

void world_level_path(const WorldInfo *world, int level, char *out, size_t size)
{
    if (level == WORLD_MAP) {
        snprintf(out, size, "levels/%s/map.txt", world->dir);
    } else {
        snprintf(out, size, "levels/%s/level_%d.txt", world->dir, level + 1);
    }
}

const char *world_name(const WorldInfo *world)
{
    return world->names[settings_language()];
}

static const struct { const char *key; ChallengeType type; bool has_value; } CHALLENGE_KEYS[] = {
    { "petals", CHALLENGE_PETALS, false }, { "nohit", CHALLENGE_NOHIT, false }, { "pushes", CHALLENGE_PUSHES, true },
    { "cranks", CHALLENGE_CRANKS, true }, { "time", CHALLENGE_TIME, true },
};

static bool parse_challenge(const char *line, Challenge out[LEVEL_MAX_ENTRANCES])
{
    int level = 0;
    char key[16] = "";
    int value = 0;
    int fields = sscanf(line, "%d %15s %d", &level, key, &value);

    if (fields < 2 || level < 1 || level > LEVEL_MAX_ENTRANCES) {
        return false;
    }
    for (size_t i = 0; i < sizeof(CHALLENGE_KEYS) / sizeof(CHALLENGE_KEYS[0]); i++) {
        if (strcmp(key, CHALLENGE_KEYS[i].key) == 0) {
            if (CHALLENGE_KEYS[i].has_value != (fields == 3) || (fields == 3 && value < 1)) {
                return false;
            }
            out[level - 1] = (Challenge){ CHALLENGE_KEYS[i].type, value };
            return true;
        }
    }
    return false;
}

bool challenges_load(const WorldInfo *world, Challenge out[LEVEL_MAX_ENTRANCES])
{
    char path[WORLD_PATH_MAX];
    snprintf(path, sizeof(path), "levels/%s/challenges.txt", world->dir);
    memset(out, 0, sizeof(Challenge) * LEVEL_MAX_ENTRANCES);
    char *text = FileExists(path) ? LoadFileText(path) : NULL;
    int line_number = 0;
    bool ok = true;

    for (char *line = text; line != NULL && *line != '\0'; ) {
        char *end = strchr(line, '\n');
        char buffer[WORLD_LINE_MAX];
        int length = (end != NULL) ? (int)(end - line) : (int)strlen(line);

        line_number++;
        snprintf(buffer, sizeof(buffer), "%.*s", length, line);
        line = (end != NULL) ? end + 1 : NULL;
        if (buffer[0] == '#' || buffer[strspn(buffer, " \t\r")] == '\0') {
            continue;
        }
        if (!parse_challenge(buffer, out)) {
            TraceLog(LOG_ERROR, "CHALLENGES: [%s] line %d: expected 'LEVEL petals|nohit|pushes N|cranks N|time S'", path, line_number);
            ok = false;
        }
    }
    if (text != NULL) {
        UnloadFileText(text);
    }
    return ok;
}

bool challenge_met(Challenge challenge, const RunStats *run)
{
    switch (challenge.type) {
    case CHALLENGE_PETALS: return run->petals >= run->petal_total;
    case CHALLENGE_NOHIT:  return run->hits == 0;
    case CHALLENGE_PUSHES: return run->pushes <= challenge.value;
    case CHALLENGE_CRANKS: return run->cranks <= challenge.value;
    case CHALLENGE_TIME:   return run->seconds < (float)challenge.value;
    default:               return false;
    }
}

const char *challenge_text(Challenge challenge)
{
    switch (challenge.type) {
    case CHALLENGE_PETALS: return tr(TXT_CHALLENGE_PETALS);
    case CHALLENGE_NOHIT:  return tr(TXT_CHALLENGE_NOHIT);
    case CHALLENGE_PUSHES: return TextFormat(tr(TXT_CHALLENGE_PUSHES), challenge.value);
    case CHALLENGE_CRANKS: return TextFormat(tr(TXT_CHALLENGE_CRANKS), challenge.value);
    case CHALLENGE_TIME:   return TextFormat(tr(TXT_CHALLENGE_TIME), challenge.value);
    default:               return "";
    }
}
