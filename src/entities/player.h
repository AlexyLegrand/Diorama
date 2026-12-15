#ifndef PLAYER_H
#define PLAYER_H

#include "raylib.h"
#include "world/blocktype.h"
#include "world/level.h"
#include "world/movement.h"

typedef enum {
    ANIM_IDLE,
    ANIM_WALK,
    ANIM_CLIMB,
    ANIM_VICTORY,
    ANIM_PUSH_START,
    ANIM_PUSH,
    ANIM_CRANK,
    ANIM_ROCKET_LAUNCH,
    ANIM_BUMP,
    ANIM_BUMP_HARD,
    ANIM_COUNT
} PlayerAnim;

typedef struct {
    Model model;
    ModelAnimation *anims;
    int anim_count;
    int anim_lookup[ANIM_COUNT];
    PlayerAnim current;
    PlayerAnim previous;
    float frame;
    float previous_frame;
    float blend;
    int x;
    int y;
    int z;
    Direction dir;
    Vector3 position;
    MovePath path;
    int path_index;
    Vector3 segment_start;
    float segment_progress;
    bool moving;
    bool crate_moving;
    Vector3 crate_position;
    Cell crate_cell;
    bool celebrating;
    bool crank_requested;
    float push_wait;
    bool was_pushing;
    float lean;
    bool cranking;
    float crank_progress;
    float climb_distance;  /* distance climbed since the last ladder sound */
    Vector3 path_origin;   /* where the current ladder or stairs move began */
    float path_s;          /* signed distance along that path, 0 = origin */
    float path_speed;      /* signed speed along the path, units/s */
    bool path_controlled;  /* the path follows the input (ladders and stairs) */
    int input_y;           /* screen-vertical key: +1 up, -1 down */
    bool bumping;
    PlayerAnim bump_anim;
    float bump_lock;
    int pushes;           /* crate pushes since the level started */
    float invulnerable;   /* seconds left of the blink after a hit */
    float knock_time;     /* seconds left of the knock-back slide */
    Vector2 knock;        /* knock-back velocity, units/s */
    float facing_angle;
    float squash;
    bool slide_thud;
    float slide_puff_timer;
    float windup;
    float hop;
    Vector3 velocity;
    Vector2 input_dir;
    bool input_held;
    bool walking;
    float anim_rate;
    float turn_goal;
    bool free_turn;
    float commit_time;
    int commit_dir;
    bool commit_spent;
    float step_distance;
    bool wall_bumped;
    float idle_time;
    float fidget;
    bool fidget_began; /* true for the one frame the idle fidget starts */
    bool crate_bounce;
    float crate_bounce_age;
} Player;

Player player_load(int x, int y, int z, Direction dir);

void player_unload(Player *player);

void player_set_anim(Player *player, PlayerAnim anim);

void player_place(Player *player, int x, int y, int z);

void player_celebrate(Player *player, float camera_yaw);

bool player_is_idle(const Player *player);

bool player_pushing(const Player *player);

void player_board_rocket(Player *player, Vector3 start, Direction dir);

float player_model_angle(Direction dir);

float player_anim_duration(const Player *player, PlayerAnim anim);

void player_set_crank(Player *player, bool active, float progress);

void player_update(Player *player, Level *level, float camera_yaw, bool can_move);

bool player_moving_crate(const Player *player, GridPos *cell, Vector3 *position, Cell *crate);

bool player_usable_crank(const Player *player, const Level *level, GridPos *crank);

bool player_crate_bounce(const Player *player, GridPos *cell, float *squash);

/* A hit: knock-back along `away` (unit vector), hard bump, 1.5 s of invulnerability. */
void player_hurt(Player *player, Vector2 away);

bool player_invulnerable(const Player *player);

void player_draw(const Player *player);

void player_draw_silhouette(const Player *player);

#endif
