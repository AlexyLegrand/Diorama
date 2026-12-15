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
#define LEVEL_MAX_PLATES 16
#define LEVEL_MAX_ENEMIES 8
#define LEVEL_MAX_PETALS 64
#define LEVEL_MAX_TOGGLES 32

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
    VEG_FENCE,
    VEG_SIGN,
    VEG_PILLAR,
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
    int plate_count;
    GridPos plates[LEVEL_MAX_PLATES];          /* "_": floor plates (cells stay empty) */
    int toggle_count;
    GridPos toggles[LEVEL_MAX_TOGGLES];        /* "R" raised at start (BLOCK_TOGGLE), "L" lowered (empty) */
    bool toggle_raised_at_start[LEVEL_MAX_TOGGLES];
    int enemy_count;
    GridPos enemies[LEVEL_MAX_ENEMIES];        /* "X" patrols along x (starts east), "Z" along z (starts south) */
    Direction enemy_dirs[LEVEL_MAX_ENEMIES];
    int petal_count;
    GridPos petals[LEVEL_MAX_PETALS];          /* "$": golden petals (cells stay empty) */
    int decor_count;
    Decor decor[LEVEL_MAX_DECOR];
    Cell cells[LEVEL_MAX_HEIGHT][LEVEL_MAX_WIDTH][LEVEL_MAX_DEPTH];
    /* Render variant of BLOCK_GROUND cells: 0 default, 1 stone (S), 2 wood (W), 3 brick (K). Visual only. */
    unsigned char material[LEVEL_MAX_HEIGHT][LEVEL_MAX_WIDTH][LEVEL_MAX_DEPTH];
    bool crate_blocked[LEVEL_MAX_HEIGHT][LEVEL_MAX_WIDTH][LEVEL_MAX_DEPTH]; /* live: a Burr stands or heads there; the solver leaves it zero */
} Level;

/* Min and max cell of the non-empty cells (zero when the level is empty). */
void level_bounds(const Level *level, Vector3 *min, Vector3 *max);

bool level_load(Level *level, const char *path);

bool level_parse(Level *level, const char *text, const char *name);

Vector3 level_center(const Level *level);

void level_draw(const Level *level, const GridPos *hidden, bool hide_platforms);

#endif
