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

/* Sprout at (x, y, z) can stand there: the cell is passable and the floor below is walkable. */
bool movement_can_stand(const Level *level, int x, int y, int z);

/* A crank is next to (x, y, z) in direction dir, with its wheel facing the player: the crank can be turned. */
bool movement_facing_crank(const Level *level, int x, int y, int z, Direction dir);

void movement_apply(Level *level, const MovePath *path);

#define CLIMB_INPUT_DOT 0.3f  /* input within about 72 degrees of the path axis counts as forward/backward */

typedef enum { PATH_INSIDE, PATH_AT_START, PATH_AT_END } PathSpot;

/* A ladder or stairs move: played under the input instead of to the end (a change of floor or a climbing point). */
bool movement_path_controlled(const MovePath *path, int start_y);

/* Segment i of a controlled ladder path that plays by itself once entered (the hop over the top, the step out). */
bool movement_path_auto(const MovePath *path, int segment);

float movement_path_length(const MovePath *path, Vector3 origin);

/* Moves *s by delta along the path from origin, clamped to [0, length]. Writes the position, the segment index and
 * the progress t (0..1) inside that segment. */
PathSpot movement_path_seek(const MovePath *path, Vector3 origin, float *s, float delta,
                            Vector3 *position, int *segment, float *t);

/* +1 forward, -1 backward, 0 none. want: camera-relative input as a world (x, z) unit vector or zero;
 * screen_y: +1 up key, -1 down key, 0 none. */
int movement_path_input(const MovePath *path, int start_y, Vector2 want, int screen_y);

Direction movement_input_direction(float camera_yaw, int input_x, int input_y);

#endif
