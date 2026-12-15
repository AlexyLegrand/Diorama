#ifndef BURR_H
#define BURR_H

#include <stdbool.h>
#include "raylib.h"
#include "world/level.h"

#define BURR_SPEED       1.4f   /* cells per second */
#define BURR_HIT_RADIUS  0.6f
#define BURR_TURN_PAUSE  0.35f
#define BURR_HIT_PAUSE   0.6f

#define BURR_EVENT_TURN (1 << 0)
#define BURR_EVENT_POOF (1 << 1)

typedef struct {
    GridPos cell;      /* cell being left (or stood in) */
    GridPos target;    /* cell being entered when moving */
    Direction dir;
    bool moving;
    bool alive;
    float progress;    /* 0..1 from cell to target */
    float pause;       /* seconds left before it walks again */
    float turn_spin;   /* 1 -> 0 while turning around */
    float phase;       /* animation clock */
    float poof;        /* seconds since it was knocked out (draw only) */
} Burr;

void burrs_reset(const Level *level);

/* Advances every Burr (a crate still falling cannot crush one yet); returns BURR_EVENT_* flags for sounds and dust. */
int burrs_update(const Level *level, float dt, bool crate_falling);

const Burr *burrs_list(int *count);

Vector3 burr_position(const Burr *burr);

/* Cells holding a living Burr or about to be entered by one. */
int burrs_cells(GridPos *out, int max);

bool burrs_hit(Vector3 player_pos);

/* The Burr touching the player turns around and waits. */
void burrs_turn_from(Vector3 player_pos);

/* Knocks out the living Burr standing in the cell. */
bool burrs_crush_at(GridPos cell);

/* A living Burr stands in or heads to the cell. */
bool burrs_in_cell(GridPos cell);

#endif
