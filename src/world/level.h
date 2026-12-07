#ifndef LEVEL_H
#define LEVEL_H

#include <stdbool.h>
#include "raylib.h"
#include "world/blocktype.h"

#define LEVEL_MAX_WIDTH  12
#define LEVEL_MAX_HEIGHT 10
#define LEVEL_MAX_DEPTH  12
#define LEVEL_MAX_ENTRANCES 9
#define LEVEL_MAX_DECOR 256
#define LEVEL_MAX_COLLECTIBLES 32

typedef enum {
    VEG_TREE_ROUND,
    VEG_TREE_PINE,
    VEG_BUSH,
    VEG_FERN,
    VEG_GRASS,
    VEG_FLOWERS,
    VEG_MUSHROOMS,
    VEG_IVY,
    VEG_VINE,
    VEG_COUNT
} Vegetation;

typedef struct {
    int x;
    int y;
    int z;
} GridPos;

typedef struct {
    Vegetation kind;
    GridPos pos;
} Decor;

typedef struct {
    int width;
    int height;
    int depth;
    int start_x;
    int start_y;
    int start_z;
    int entrance_count;
    GridPos entrances[LEVEL_MAX_ENTRANCES];
    bool has_portal_next;
    bool has_portal_prev;
    GridPos portal_next;
    GridPos portal_prev;
    int collectible_count;
    GridPos collectibles[LEVEL_MAX_COLLECTIBLES];
    int decor_count;
    Decor decor[LEVEL_MAX_DECOR];
    Cell cells[LEVEL_MAX_HEIGHT][LEVEL_MAX_WIDTH][LEVEL_MAX_DEPTH];
} Level;

/* Min and max cell of the non-empty cells (zero when the level is empty). */
void level_bounds(const Level *level, Vector3 *min, Vector3 *max);

bool level_load(Level *level, const char *path);

bool level_parse(Level *level, const char *text, const char *name);

Vector3 level_center(const Level *level);

void level_draw(const Level *level, const GridPos *hidden, bool hide_platforms);

#endif
