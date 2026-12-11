#ifndef MOVEMENT_H
#define MOVEMENT_H

#include <stdbool.h>
#include "world/level.h"

#define PATH_MAX_POINTS 4

typedef struct {
    Vector3 position;
    bool climbing;
    Direction facing;
} PathPoint;

typedef struct {
    PathPoint points[PATH_MAX_POINTS];
    int count;
    int end_x;
    int end_y;
    int end_z;
    bool push;
    bool slide;
    GridPos crate_from;
    GridPos crate_side;
    GridPos crate_to;
} MovePath;

#define WALK_WALL_RADIUS 0.30f  /* half-size of Sprout's footprint against solid blocks */
#define WALK_EDGE_RADIUS 0.15f  /* against a void edge: Sprout may stand closer to the drop */
#define WALK_MAX_STEP    0.25f  /* largest delta per call on one axis; the caller substeps */

typedef struct {
    bool blocked[4];      /* per Direction: the move on that axis was clamped this call */
    bool crossed_ice;     /* the center entered a cell whose floor is ice; the rest of the delta was dropped */
    GridPos from;         /* cell the center left when crossed_ice */
    Direction cross_dir;  /* axis of that crossing */
} WalkResult;

/* Moves the center (position.x, position.z) on floor y by (dx, dz), X then Z, against cells Sprout cannot stand in. */
WalkResult movement_walk(const Level *level, int y, Vector3 *position, float dx, float dz);

bool movement_plan(const Level *level, int x, int y, int z, Direction dir, MovePath *path);

void movement_apply(Level *level, const MovePath *path);

Direction movement_input_direction(float camera_yaw, int input_x, int input_y);

#endif
