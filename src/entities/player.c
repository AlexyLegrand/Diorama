#include "core/settings.h"
#include "entities/player.h"
#include "render/lighting.h"
#include "raymath.h"
#include "rlgl.h"
#include "core/sfx.h"
#include "core/camera.h"
#include "render/dust.h"
#include <assert.h>
#include <string.h>
#include <math.h>

#define PLAYER_MODEL_PATH "assets/sprout/sprout.glb"
#define PLAYER_SCALE      0.7f
#define ANIM_FPS          60.0f
#define BLEND_DURATION    0.2f
#define WALK_SPEED        2.5f
#define SLIDE_SPEED       6.0f
#define SLIDE_LEAN        (-0.12f)
#define SLIDE_PUFF_INTERVAL 0.07f
#define SLIDE_START_PUFFS 4
#define SLIDE_STOP_PUFFS  8
#define SLIDE_THUD_SQUASH 0.16f
#define CLIMB_SPEED       1.5f
#define CLIMB_WALL_OFFSET   0.24f /* drawn shift toward the wall on a ladder: hands on the rungs (measured) */
#define CLIMB_STEP_DISTANCE 1.0f  /* one ladder sound per floor climbed, either way */
#define CRATE_FALL_SPEED  5.0f
#define PUSH_LEAN         0.2f
#define LEAN_SPEED        10.0f
#define CRANK_LEAN        (1.0f - PLAYER_SCALE)
#define TURN_SPEED        18.0f
#define WALK_ACCEL        20.0f /* units/s^2: full speed in 0.125 s */
#define WALK_DECEL        30.0f /* stop from full speed in about 0.08 s */
#define WALK_TURN_SLOW    0.35f /* speed factor when facing 90 degrees away from the input, 1 when aligned */
#define WALK_ANIM_MIN     0.15f /* below this speed the Idle animation plays */
#define WALK_ANIM_RATE_MIN 0.4f /* walk animation playback never slower than this */
#define HURT_INVULNERABLE_TIME 1.5f
#define HURT_BLINK_HZ          10.0f
#define HURT_KNOCK_SPEED       4.0f   /* units/s away from the Burr */
#define HURT_KNOCK_TIME        0.35f
#define STEP_DISTANCE     0.6f  /* one footstep sound and dust puff every 0.6 units walked */
#define FACE_MIN_DOT      0.69f /* input must point at a face within about 46 degrees (diagonals count) */
#define BUMP_MIN_DOT      0.9f
#define COMMIT_TIME       0.12f /* push against a ladder, stairs, crate or crank this long to use it */
#define ALIGN_SPEED       3.0f  /* units/s: sideways glide onto the lane while committing */
#define ALIGN_DONE        0.01f
#define BUMP_MIN_SPEED    (0.7f * WALK_SPEED)
#define MAX_DT            (1.0f / 30.0f)
#define PATH_END_SPEED    0.6f  /* share of WALK_SPEED kept when a held key walks on after a ladder or stairs */
#define REVERSE_DOT       (-0.707f)
#define CELEBRATE_EASE    12.0f
#define SPEED_EPS         0.01f
#define SQUASH_LAND       0.12f
#define SQUASH_RECOVER    9.0f
#define DUST_STEP_PUFFS   3
#define DUST_LAND_PUFFS   7
#define WINDUP_TIME       0.05f
#define WINDUP_SQUASH     0.08f
#define TURN_SPOT_TIME    0.1f
#define IDLE_FIDGET_DELAY 6.0f
#define IDLE_FIDGET_TIME  2.4f
#define IDLE_FIDGET_ANGLE 25.0f
#define LADDER_HOP        0.15f
#define CRATE_BOUNCE_TIME 0.3f
#define CRATE_BOUNCE_SQUASH 0.15f
#define STAIR_STEP_HEIGHT 0.25f /* stairs.glb has 4 treads per level */

static const char *ANIM_NAMES[ANIM_COUNT] = {
    [ANIM_IDLE]    = "Idle",
    [ANIM_WALK]    = "Walk",
    [ANIM_CLIMB]   = "Climb",
    [ANIM_VICTORY]    = "Victory",
    [ANIM_PUSH_START] = "PushStart",
    [ANIM_PUSH]       = "Push",
    [ANIM_CRANK]      = "Crank",
    [ANIM_ROCKET_LAUNCH] = "RocketLaunch",
    [ANIM_BUMP]       = "BumpLight",
    [ANIM_BUMP_HARD]  = "Bump",
};

static const int AXIS_X[4] = { [DIR_NORTH] = 0, [DIR_EAST] = 1, [DIR_SOUTH] = 0, [DIR_WEST] = -1 };
static const int AXIS_Z[4] = { [DIR_NORTH] = -1, [DIR_EAST] = 0, [DIR_SOUTH] = 1, [DIR_WEST] = 0 };

float player_model_angle(Direction dir)
{
    static const float angles[] = {
        [DIR_SOUTH] = 0.0f,
        [DIR_EAST]  = 90.0f,
        [DIR_NORTH] = 180.0f,
        [DIR_WEST]  = 270.0f,
    };

    return angles[dir];
}

Player player_load(int x, int y, int z, Direction dir)
{
    Player player = {0};

    player.model = LoadModel(PLAYER_MODEL_PATH);
    lighting_apply(&player.model);
    player.anims = LoadModelAnimations(PLAYER_MODEL_PATH, &player.anim_count);
    for (int i = 0; i < ANIM_COUNT; i++) {
        player.anim_lookup[i] = -1;
        for (int j = 0; j < player.anim_count; j++) {
            if (strcmp(player.anims[j].name, ANIM_NAMES[i]) == 0) {
                player.anim_lookup[i] = j;
            }
        }
        if (player.anim_lookup[i] == -1) {
            TraceLog(LOG_WARNING, "PLAYER: animation '%s' not found", ANIM_NAMES[i]);
        }
    }
    player.current = ANIM_IDLE;
    player.previous = ANIM_IDLE;
    player.blend = 1.0f;
    player.dir = dir;
    player_place(&player, x, y, z);
    return player;
}

void player_place(Player *player, int x, int y, int z)
{
    player->x = x;
    player->y = y;
    player->z = z;
    player->position.x = (float)x;
    player->position.y = (float)y;
    player->position.z = (float)z;
    player->moving = false;
    player->crate_moving = false;
    player->celebrating = false;
    player->push_wait = 0.0f;
    player->was_pushing = false;
    player->lean = 0.0f;
    player->path_controlled = false;
    player->path_speed = 0.0f;
    player->cranking = false;
    player->bumping = false;
    player->bump_lock = 0.0f;
    player->invulnerable = 0.0f;
    player->knock_time = 0.0f;
    player->pushes = 0;
    player->facing_angle = player_model_angle(player->dir);
    player->squash = 0.0f;
    player->slide_thud = false;
    player->slide_puff_timer = 0.0f;
    player->velocity = (Vector3){0};
    player->input_held = false;
    player->walking = false;
    player->anim_rate = 1.0f;
    player->free_turn = false;
    player->commit_time = 0.0f;
    player->commit_dir = -1;
    player->commit_spent = false;
    player->step_distance = 0.0f;
    player->wall_bumped = false;
    player->windup = 0.0f;
    player->hop = 0.0f;
    player->idle_time = 0.0f;
    player->fidget = 0.0f;
    player->fidget_began = false;
}

void player_set_crank(Player *player, bool active, float progress)
{
    player->cranking = active;
    player->crank_progress = progress;
}

void player_celebrate(Player *player, float camera_yaw)
{
    player->celebrating = true;
    player->dir = movement_input_direction(camera_yaw, 0, -1);
    player_set_anim(player, ANIM_VICTORY);
}

bool player_is_idle(const Player *player)
{
    return !player->moving && !player->crate_moving;
}

void player_unload(Player *player)
{
    UnloadModelAnimations(player->anims, player->anim_count);
    UnloadModel(player->model);
}

static bool anim_loops(PlayerAnim anim)
{
    return anim != ANIM_PUSH_START && anim != ANIM_ROCKET_LAUNCH && anim != ANIM_BUMP && anim != ANIM_BUMP_HARD;
}

static float advance_frame(float frame, ModelAnimation anim, float dt, bool loops)
{
    float frame_count = (float)anim.keyframeCount;
    float last_frame = frame_count - 1.0f;
    float next = frame + dt * ANIM_FPS;

    if (!loops) {
        return fminf(next, fmaxf(last_frame - 1.0f, 0.0f));
    }
    while (next >= frame_count) {
        next -= frame_count;
    }
    return next;
}

void player_set_anim(Player *player, PlayerAnim anim)
{
    if (anim == player->current || player->anim_lookup[anim] == -1) {
        return;
    }
    player->previous = player->current;
    player->previous_frame = player->frame;
    player->current = anim;
    player->frame = 0.0f;
    player->blend = 0.0f;
}

static float push_start_duration(const Player *player)
{
    int index = player->anim_lookup[ANIM_PUSH_START];
    if (index == -1) {
        return 0.0f;
    }
    return (float)player->anims[index].keyframeCount / ANIM_FPS;
}

static bool facing_crank(const Player *player, const Level *level, Direction dir)
{
    return movement_facing_crank(level, player->x, player->y, player->z, dir);
}

/* The crank Sprout could turn right now (idle, next to it, on the wheel side), if any. */
bool player_usable_crank(const Player *player, const Level *level, GridPos *crank)
{
    static const int DX[4] = { [DIR_NORTH] = 0, [DIR_EAST] = 1, [DIR_SOUTH] = 0, [DIR_WEST] = -1 };
    static const int DZ[4] = { [DIR_NORTH] = -1, [DIR_EAST] = 0, [DIR_SOUTH] = 1, [DIR_WEST] = 0 };

    if (!player_is_idle(player) || player->celebrating) {
        return false;
    }
    for (int dir = 0; dir < 4; dir++) {
        if (facing_crank(player, level, (Direction)dir)) {
            *crank = (GridPos){ player->x + DX[dir], player->y, player->z + DZ[dir] };
            return true;
        }
    }
    return false;
}

static bool path_climbs(const MovePath *path)
{
    for (int i = 0; i < path->count; i++) {
        if (path->points[i].climbing) {
            return true;
        }
    }
    return false;
}

static void start_bump(Player *player)
{
    player_set_anim(player, ANIM_BUMP);
    player->frame = 0.0f;
    player->bump_anim = ANIM_BUMP;
    player->bumping = player->anim_lookup[ANIM_BUMP] != -1;
    player->bump_lock = 0.0f;
}

static bool bump_finished(const Player *player)
{
    int index = player->anim_lookup[player->bump_anim];

    return index == -1 || player->frame >= player->anims[index].keyframeCount - 2;
}

static Vector3 feet_position(const Player *player)
{
    Vector3 feet = player->position;

    feet.y -= 0.5f;
    return feet;
}

/* A slide ends with a thud only against something solid, not where the ice just ends or at the seed. */
static bool slide_ends_on_wall(const Level *level, const MovePath *path, Direction dir)
{
    static const int DX[4] = { [DIR_NORTH] = 0, [DIR_EAST] = 1, [DIR_SOUTH] = 0, [DIR_WEST] = -1 };
    static const int DZ[4] = { [DIR_NORTH] = -1, [DIR_EAST] = 0, [DIR_SOUTH] = 1, [DIR_WEST] = 0 };
    int x = path->end_x + DX[dir];
    int z = path->end_z + DZ[dir];

    if (!path->slide || level->cells[path->end_y][path->end_x][path->end_z].type == BLOCK_STAR) {
        return false;
    }
    if (x < 0 || x >= level->width || z < 0 || z >= level->depth) {
        return true;
    }
    return level->cells[path->end_y][x][z].type != BLOCK_EMPTY;
}

static void footstep(Player *player, float distance)
{
    player->step_distance += distance;
    if (player->step_distance >= STEP_DISTANCE) {
        player->step_distance -= STEP_DISTANCE;
        sfx_play(SFX_STEP);
        dust_spawn(feet_position(player), 1);
    }
}

/* Starts the planned player->path; from_rest adds the wind-up squash and puffs of a step taken from a standstill. */
static void begin_path(Player *player, Level *level, Direction dir, bool from_rest)
{
    bool push = player->path.push;

    if (push) {
        GridPos from = player->path.crate_from;
        GridPos to = player->path.crate_to;
        player->crate_cell = level->cells[from.y][from.x][from.z];
        player->crate_position.x = (float)from.x;
        player->crate_position.y = (float)from.y;
        player->crate_position.z = (float)from.z;
        player->crate_moving = true;
        movement_apply(level, &player->path);
        player->pushes++;
        assert(!(to.x == player->x && to.y == player->y && to.z == player->z));
        if (!player->was_pushing) {
            player->push_wait = push_start_duration(player);
            sfx_play(SFX_PUSH_START);
        }
    }
    player->slide_thud = slide_ends_on_wall(level, &player->path, dir);
    player->slide_puff_timer = 0.0f;
    player->path_origin = player->position;
    player->path_s = 0.0f;
    player->path_controlled = movement_path_controlled(&player->path, player->y);
    player->path_speed = player->path.points[0].climbing ? CLIMB_SPEED : WALK_SPEED;
    player->climb_distance = CLIMB_STEP_DISTANCE; /* the first rung sounds at once */
    player->windup = (from_rest && !push && !player->path.slide && !player->path_controlled) ? WINDUP_TIME : 0.0f;
    if (player->path.slide) {
        dust_spawn_snow(feet_position(player), SLIDE_START_PUFFS);
    } else if (from_rest && !push) {
        dust_spawn(feet_position(player), DUST_STEP_PUFFS);
        player->step_distance = STEP_DISTANCE * 0.5f;
    }
    player->dir = dir;
    player->velocity = (Vector3){0};
    player->free_turn = false;
    player->walking = false;
    player->commit_time = 0.0f;
    player->commit_dir = -1;
    player->moving = true;
    player->bumping = false;
    player->path_index = 0;
    player->segment_start = player->position;
    player->segment_progress = 0.0f;
}

static bool any_key_pressed(void)
{
    return IsKeyPressed(settings_key(ACTION_UP)) || IsKeyPressed(settings_key(ACTION_LEFT))
           || IsKeyPressed(settings_key(ACTION_DOWN)) || IsKeyPressed(settings_key(ACTION_RIGHT));
}

static bool on_ice_floor(const Level *level, const Player *player)
{
    return player->y > 0 && level->cells[player->y - 1][player->x][player->z].type == BLOCK_ICE;
}

/* On ice the grid rules stay: one key press, one grid move or slide. */
static void update_ice(Player *player, Level *level, float camera_yaw, int input_x, int input_y)
{
    bool fresh_press = any_key_pressed();

    player->free_turn = false;
    player->walking = false;
    player->velocity = (Vector3){0};
    if (input_x == 0 && input_y == 0) {
        return;
    }
    Direction dir = movement_input_direction(camera_yaw, input_x, input_y);
    if (dir == (Direction)((player->dir + 2) % 4)) {
        player->dir = dir;
        player->bump_lock = TURN_SPOT_TIME; /* quick turn, then the held key moves */
        return;
    }
    if (input_x != 0 && input_y != 0 && !movement_plan(level, player->x, player->y, player->z, dir, &player->path)) {
        /* Two keys held and the picked axis is walled: take the other one, as free walking slides along walls. */
        Direction other = movement_input_direction(camera_yaw, input_x, 0);
        dir = other == dir ? movement_input_direction(camera_yaw, 0, input_y) : other;
    }
    player->dir = dir;
    if (!movement_plan(level, player->x, player->y, player->z, dir, &player->path)) {
        player->crank_requested = fresh_press && facing_crank(player, level, dir);
        if (fresh_press && !player->crank_requested && !(player->bumping && !bump_finished(player))) {
            sfx_play(SFX_BUMP);
            start_bump(player);
        }
        return;
    }
    begin_path(player, level, dir, fresh_press);
}

static Vector2 world_input(float camera_yaw, int input_x, int input_y)
{
    float move_x = -cosf(camera_yaw) * (float)input_y + sinf(camera_yaw) * (float)input_x;
    float move_z = -sinf(camera_yaw) * (float)input_y - cosf(camera_yaw) * (float)input_x;
    float length = sqrtf(move_x * move_x + move_z * move_z);

    if (length < SPEED_EPS) {
        return (Vector2){0};
    }
    return (Vector2){ move_x / length, move_z / length };
}

static Direction nearest_dir(float angle)
{
    static const Direction BY_QUARTER[4] = { DIR_SOUTH, DIR_EAST, DIR_NORTH, DIR_WEST };
    int quarter = (int)floorf(angle / 90.0f + 0.5f);

    return BY_QUARTER[((quarter % 4) + 4) % 4];
}

static int cell_index(float coord)
{
    return (int)floorf(coord + 0.5f);
}

/* A face worth waiting at: a crate to push, a ladder, stairs or a crank. */
static bool is_grid_action(const Player *player, const Level *level, Direction dir)
{
    MovePath path;

    if (facing_crank(player, level, dir)) {
        return true;
    }
    return movement_plan(level, player->x, player->y, player->z, dir, &path)
           && (path.push || path_climbs(&path) || path.end_y != player->y);
}

static Vector2 horizontal(Vector3 v)
{
    return (Vector2){ v.x, v.z };
}

static void apply_velocity(Player *player, Vector2 target, float rate, float dt)
{
    Vector2 diff = { target.x - player->velocity.x, target.y - player->velocity.z };
    float length = sqrtf(diff.x * diff.x + diff.y * diff.y);
    float step = rate * dt;

    if (length <= step) {
        player->velocity.x = target.x;
        player->velocity.z = target.y;
        return;
    }
    player->velocity.x += diff.x / length * step;
    player->velocity.z += diff.y / length * step;
}

/* Walks the velocity for dt in safe substeps; returns what was hit. */
static WalkResult walk_step(Player *player, const Level *level, float dt)
{
    WalkResult total = {0};
    float dx = player->velocity.x * dt;
    float dz = player->velocity.z * dt;
    int steps = (int)ceilf(fmaxf(fabsf(dx), fabsf(dz)) / WALK_MAX_STEP);

    for (int i = 0; i < steps && !total.crossed_ice; i++) {
        WalkResult result = movement_walk(level, player->y, &player->position, dx / (float)steps, dz / (float)steps);
        for (int d = 0; d < 4; d++) {
            result.blocked[d] = result.blocked[d] || total.blocked[d];
        }
        total = result;
    }
    return total;
}

static void sync_cell(Player *player)
{
    player->x = cell_index(player->position.x);
    player->z = cell_index(player->position.z);
}

/* Pushing toward a grid action: slide onto the lane, then play the planned path (or ask for the crank). */
static void commit_action(Player *player, Level *level, Direction dir, float dt)
{
    bool along_x = dir == DIR_EAST || dir == DIR_WEST;
    float lane = along_x ? (float)player->z : (float)player->x;
    float offset = lane - (along_x ? player->position.z : player->position.x);
    float shift = copysignf(fminf(ALIGN_SPEED * dt, fabsf(offset)), offset);
    bool crank = facing_crank(player, level, dir);
    bool chained = player->was_pushing && player->path.points[0].facing == dir;

    if (player->commit_dir != (int)dir) {
        player->commit_dir = (int)dir;
        player->commit_time = 0.0f;
    }
    player->commit_time += dt;
    player->dir = dir;
    player->turn_goal = player_model_angle(dir);
    if (shift != 0.0f) {
        movement_walk(level, player->y, &player->position, along_x ? 0.0f : shift, along_x ? shift : 0.0f);
    }
    bool aligned = fabsf(offset) - fabsf(shift) <= ALIGN_DONE;
    bool ready = (player->commit_time >= COMMIT_TIME || chained) && aligned && !(crank && player->commit_spent);
    if (!ready) {
        return;
    }
    if (along_x) {
        player->position.z = lane;
    } else {
        player->position.x = lane;
    }
    player->velocity = (Vector3){0};
    player->commit_time = 0.0f;
    player->commit_dir = -1;
    if (crank) {
        player->crank_requested = true;
        player->commit_spent = true;
    } else if (movement_plan(level, player->x, player->y, player->z, dir, &player->path)) {
        begin_path(player, level, dir, false);
    }
}

/* The blocked face Sprout pushes toward most directly, or -1. */
static int faced_block(const WalkResult *hit, Vector2 want, float *best_dot)
{
    int best = -1;

    *best_dot = 0.0f;
    for (int d = 0; d < 4; d++) {
        float dot = want.x * (float)AXIS_X[d] + want.y * (float)AXIS_Z[d];
        if (hit->blocked[d] && dot >= FACE_MIN_DOT && dot > *best_dot + 0.001f) {
            best = d;
            *best_dot = dot;
        }
    }
    return best;
}

static void settle_contact(Player *player, Level *level, const WalkResult *hit, Vector2 want, float speed, float dt)
{
    float dot;
    int face = faced_block(hit, want, &dot);

    if (face >= 0 && is_grid_action(player, level, (Direction)face)) {
        commit_action(player, level, (Direction)face, dt);
        return;
    }
    player->commit_time = 0.0f;
    player->commit_dir = -1;
    if (face < 0) {
        player->wall_bumped = false;
        return;
    }
    bool already_bumping = player->bumping && !bump_finished(player);
    if (dot >= BUMP_MIN_DOT && !player->wall_bumped && speed >= BUMP_MIN_SPEED && !already_bumping) {
        sfx_play(SFX_BUMP);
        start_bump(player);
        player->wall_bumped = true;
    }
}

/* Free walking on a flat floor: velocity, collision, footsteps, then grid actions and ice at the contacts. */
static void update_free(Player *player, Level *level, Vector2 want, bool fresh, float dt)
{
    bool has_input = want.x != 0.0f || want.y != 0.0f;
    float speed = Vector2Length(horizontal(player->velocity));

    if (!player->free_turn) {
        player->turn_goal = player_model_angle(player->dir);
        player->free_turn = true;
    }
    if (has_input) {
        float angle = atan2f(want.x, want.y) * RAD2DEG;
        float align = want.x * sinf(player->facing_angle * DEG2RAD) + want.y * cosf(player->facing_angle * DEG2RAD);
        player->turn_goal = angle < 0.0f ? angle + 360.0f : angle;
        player->dir = nearest_dir(player->turn_goal);
        if (fresh && speed < SPEED_EPS && align < REVERSE_DOT) {
            player->bump_lock = TURN_SPOT_TIME; /* quick turn in place, then the held key walks */
            return;
        }
        if (fresh && speed < SPEED_EPS && player->windup <= 0.0f) {
            player->windup = WINDUP_TIME;
            dust_spawn(feet_position(player), DUST_STEP_PUFFS);
            player->step_distance = STEP_DISTANCE * 0.5f;
        }
    }
    if (player->windup > 0.0f) {
        player->windup -= dt;
        player->squash = WINDUP_SQUASH;
        player->walking = false;
        return;
    }
    if (player->was_pushing && (!has_input || want.x * (float)AXIS_X[player->path.points[0].facing]
                                                 + want.y * (float)AXIS_Z[player->path.points[0].facing] < FACE_MIN_DOT)) {
        player->was_pushing = false;
    }
    if (!has_input) {
        player->commit_spent = false;
    }
    float facing_dot = want.x * sinf(player->facing_angle * DEG2RAD) + want.y * cosf(player->facing_angle * DEG2RAD);
    float slow = WALK_TURN_SLOW + (1.0f - WALK_TURN_SLOW) * fmaxf(0.0f, facing_dot);
    Vector2 target = { want.x * WALK_SPEED * slow, want.y * WALK_SPEED * slow };
    apply_velocity(player, target, has_input ? WALK_ACCEL : WALK_DECEL, dt);
    if (player->commit_dir >= 0) {
        bool along_x = player->commit_dir == DIR_EAST || player->commit_dir == DIR_WEST;
        if (along_x) {
            player->velocity.z = 0.0f;
        } else {
            player->velocity.x = 0.0f;
        }
    }
    float pre_clamp_speed = Vector2Length(horizontal(player->velocity));
    Vector3 start = player->position;
    WalkResult hit = walk_step(player, level, dt);
    for (int d = 0; d < 4; d++) {
        if (hit.blocked[d] && (d == DIR_EAST || d == DIR_WEST)) {
            player->velocity.x = 0.0f;
        } else if (hit.blocked[d]) {
            player->velocity.z = 0.0f;
        }
    }
    footstep(player, Vector2Distance(horizontal(start), horizontal(player->position)));
    if (hit.crossed_ice) {
        player->x = hit.from.x;
        player->z = hit.from.z;
        if (movement_plan(level, hit.from.x, player->y, hit.from.z, hit.cross_dir, &player->path)) {
            assert(!player->path.push);
            begin_path(player, level, hit.cross_dir, false);
        } else {
            player->position.x = (float)hit.from.x;
            player->position.z = (float)hit.from.z;
        }
        return;
    }
    sync_cell(player);
    settle_contact(player, level, &hit, want, pre_clamp_speed, dt);
    if (player->moving) {
        return;
    }
    float now = Vector2Length(horizontal(player->velocity));
    player->walking = now >= WALK_ANIM_MIN;
    player->anim_rate = fmaxf(WALK_ANIM_RATE_MIN, now / WALK_SPEED);
}

static void sync_push_frame(Player *player)
{
    int index = player->anim_lookup[ANIM_PUSH];
    if (index == -1) {
        return;
    }
    float last_frame = (float)(player->anims[index].keyframeCount - 1);
    float progress = fminf(player->segment_progress, 1.0f);

    player->frame = progress * last_frame;
}

static void sync_crank_frame(Player *player)
{
    int index = player->anim_lookup[ANIM_CRANK];
    if (index == -1) {
        return;
    }
    float last_frame = (float)(player->anims[index].keyframeCount - 1);
    player->frame = player->crank_progress * last_frame;
}

static int sign_of(int value)
{
    return (value > 0) - (value < 0);
}

/* Cell right after crate_from: where the crate is when the push step ends (a slide goes on from there). */
static Vector3 crate_first_cell(const MovePath *path)
{
    GridPos from = path->crate_from;
    GridPos side = path->crate_side;

    return (Vector3){ (float)(from.x + sign_of(side.x - from.x)), (float)from.y, (float)(from.z + sign_of(side.z - from.z)) };
}

static void finish_crate_slide(Player *player)
{
    if (!player->crate_moving) {
        return;
    }
    GridPos side = player->path.crate_side;
    player->crate_position = crate_first_cell(&player->path);
    bool at_side = player->crate_position.x == (float)side.x && player->crate_position.z == (float)side.z;
    if (at_side && player->path.crate_to.y == side.y) {
        player->crate_moving = false;
    }
}

static void finish_path(Player *player)
{
    player->path_controlled = false;
    player->moving = false;
    player->was_pushing = player->path.push;
    finish_crate_slide(player);
    if (player->path.slide) {
        dust_spawn_snow(feet_position(player), SLIDE_STOP_PUFFS);
        if (player->slide_thud) {
            sfx_play(SFX_BUMP);
            player->squash = SLIDE_THUD_SQUASH;
        }
    }
    if (player->input_held && !player->path.slide) {
        player->velocity.x = player->input_dir.x * WALK_SPEED * PATH_END_SPEED;
        player->velocity.z = player->input_dir.y * WALK_SPEED * PATH_END_SPEED;
    }
    bool changed_floor = player->path.end_y != player->y;
    player->x = player->path.end_x;
    player->y = player->path.end_y;
    player->z = player->path.end_z;
    if (changed_floor) {
        player->squash = SQUASH_LAND;
        dust_spawn(feet_position(player), DUST_LAND_PUFFS);
    }
}

static float approach(float value, float target, float step)
{
    if (value < target) {
        return fminf(value + step, target);
    }
    return fmaxf(value - step, target);
}

/* The held key walked Sprout back to where the move began: the move is cancelled, his cell never changed. */
static void cancel_path(Player *player)
{
    player->moving = false;
    player->path_controlled = false;
    player->position = player->path_origin;
    player->hop = 0.0f;
    player->free_turn = false;
    player->commit_time = 0.0f;
    player->commit_dir = -1;
    player->velocity = (Vector3){0};
    if (player->input_held) {
        player->velocity.x = player->input_dir.x * WALK_SPEED * PATH_END_SPEED;
        player->velocity.z = player->input_dir.y * WALK_SPEED * PATH_END_SPEED;
    }
}

static void update_path_speed(Player *player, int segment, float dt)
{
    PathPoint point = player->path.points[segment];
    float speed = point.climbing ? CLIMB_SPEED : WALK_SPEED;

    if (movement_path_auto(&player->path, segment)) {
        player->path_speed = (player->path_speed < 0.0f ? -1.0f : 1.0f) * speed;
        return;
    }
    int sign = movement_path_input(&player->path, player->y, player->input_dir, player->input_y);
    float target = (float)sign * speed;
    bool speeding_up = fabsf(target) > fabsf(player->path_speed) && target * player->path_speed >= 0.0f;

    player->path_speed = approach(player->path_speed, target, (speeding_up ? WALK_ACCEL : WALK_DECEL) * dt);
}

static void animate_path(Player *player, PathPoint point, float dt)
{
    float speed = fabsf(player->path_speed);

    if (point.climbing) {
        player_set_anim(player, ANIM_CLIMB);
        int index = player->anim_lookup[ANIM_CLIMB];
        if (index != -1) {
            float count = (float)player->anims[index].keyframeCount;
            player->frame += player->path_speed / CLIMB_SPEED * dt * ANIM_FPS;
            player->frame = fmodf(fmodf(player->frame, count) + count, count);
        }
        return;
    }
    bool walking = speed >= WALK_ANIM_MIN;

    player_set_anim(player, walking ? ANIM_WALK : ANIM_IDLE);
    player->anim_rate = fmaxf(WALK_ANIM_RATE_MIN, speed / WALK_SPEED);
}

/* Ladders and stairs: Sprout moves along the path only as the input says, forward, back or not at all. */
static void advance_controlled(Player *player, float dt)
{
    int segment = player->path_index;
    float t;
    Vector3 position;

    update_path_speed(player, segment, dt);
    float delta = player->path_speed * dt;
    PathSpot spot = movement_path_seek(&player->path, player->path_origin, &player->path_s, delta, &position, &segment, &t);
    PathPoint point = player->path.points[segment];

    if (spot == PATH_AT_START && player->path_speed < 0.0f) {
        cancel_path(player);
        return;
    }
    player->position = position;
    player->path_index = segment;
    if (point.climbing || player->path_speed > 0.0f) {
        player->dir = point.facing;
    } else if (player->path_speed < 0.0f) {
        player->dir = (Direction)((point.facing + 2) % 4);
    }
    player->hop = 0.0f;
    if (segment > 0 && player->path.points[segment - 1].climbing && !point.climbing) {
        player->hop = LADDER_HOP * sinf(PI * t);
    }
    animate_path(player, point, dt);
    if (point.climbing) {
        player->climb_distance += fabsf(delta);
        if (player->climb_distance >= CLIMB_STEP_DISTANCE) {
            player->climb_distance -= CLIMB_STEP_DISTANCE;
            sfx_play(SFX_CLIMB);
        }
    } else {
        footstep(player, fabsf(delta));
    }
    if (spot == PATH_AT_END) {
        finish_path(player);
    }
}

static void advance_move(Player *player, float dt)
{
    PathPoint target = player->path.points[player->path_index];
    float length = Vector3Distance(player->segment_start, target.position);
    float speed = target.climbing ? CLIMB_SPEED : WALK_SPEED;
    bool sliding = player->path.slide && !target.climbing;

    player->dir = target.facing;
    if (player->windup > 0.0f) {
        player->windup -= dt;
        player->squash = WINDUP_SQUASH;
        return;
    }
    player->hop = 0.0f;
    if (player->path_index > 0 && player->path.points[player->path_index - 1].climbing && !target.climbing) {
        player->hop = LADDER_HOP * sinf(PI * fminf(player->segment_progress, 1.0f));
    }
    if (player->push_wait > 0.0f) {
        player->push_wait -= dt;
        player_set_anim(player, ANIM_PUSH_START);
        return;
    }
    player->anim_rate = 1.0f;
    PlayerAnim anim = ANIM_WALK;
    if (target.climbing) {
        anim = ANIM_CLIMB;
    } else if (player->path.push) {
        anim = ANIM_PUSH;
    }
    player_set_anim(player, anim);
    if (sliding) {
        speed = SLIDE_SPEED;
        player->frame = 0.0f;
        player->slide_puff_timer -= dt;
        if (player->slide_puff_timer <= 0.0f) {
            dust_spawn_snow(feet_position(player), 1);
            player->slide_puff_timer = SLIDE_PUFF_INTERVAL;
        }
    }
    if (length > 0.0f) {
        player->segment_progress += speed * dt / length;
    } else {
        player->segment_progress = 1.0f;
    }

    if (anim == ANIM_PUSH) {
        sync_push_frame(player);
    }
    Vector3 before = player->position;
    bool stepping = !sliding && !target.climbing && !player->path.push;

    if (player->segment_progress < 1.0f) {
        player->position = Vector3Lerp(player->segment_start, target.position, player->segment_progress);
        if (stepping) {
            footstep(player, Vector3Distance(before, player->position));
        }
        if (player->crate_moving) {
            GridPos from = player->path.crate_from;
            Vector3 crate_from = { (float)from.x, (float)from.y, (float)from.z };
            player->crate_position = Vector3Lerp(crate_from, crate_first_cell(&player->path), player->segment_progress);
        }
        return;
    }
    player->position = target.position;
    if (stepping) {
        footstep(player, Vector3Distance(before, player->position));
    }
    player->segment_start = target.position;
    player->segment_progress = 0.0f;
    player->path_index++;
    if (player->path_index >= player->path.count) {
        finish_path(player);
    }
}

static void update_crate_fall(Player *player, float dt)
{
    GridPos side = player->path.crate_side;
    GridPos to = player->path.crate_to;
    float landing_y = (float)to.y;
    Vector3 target = { (float)side.x, player->crate_position.y, (float)side.z };
    float distance = Vector3Distance(player->crate_position, target);

    if (distance > 0.0f) {
        float step = SLIDE_SPEED * dt;
        if (step < distance) {
            player->crate_position = Vector3Lerp(player->crate_position, target, step / distance);
            return;
        }
        player->crate_position = target;
    }
    if (to.y == side.y) {
        player->crate_moving = false;
        sfx_play(SFX_CRATE_LAND);
        return;
    }
    player->crate_position.y -= CRATE_FALL_SPEED * dt;
    if (player->crate_position.y <= landing_y) {
        player->crate_position.y = landing_y;
        player->crate_moving = false;
        sfx_play(SFX_CRATE_LAND);
        camera_shake();
        player->crate_bounce = true;
        player->crate_bounce_age = 0.0f;
        dust_spawn((Vector3){ (float)side.x, landing_y - 0.5f, (float)side.z }, DUST_LAND_PUFFS);
    }
}

bool player_moving_crate(const Player *player, GridPos *cell, Vector3 *position, Cell *crate)
{
    if (!player->crate_moving) {
        return false;
    }
    *cell = player->path.crate_to;
    *position = player->crate_position;
    *crate = player->crate_cell;
    return true;
}

/* A crate that just landed after a fall: squashes to 0.85 high and springs back. */
bool player_crate_bounce(const Player *player, GridPos *cell, float *squash)
{
    if (!player->crate_bounce) {
        return false;
    }
    float t = player->crate_bounce_age / CRATE_BOUNCE_TIME;

    *cell = player->path.crate_to;
    *squash = CRATE_BOUNCE_SQUASH * expf(-5.0f * t) * cosf(2.0f * PI * t);
    return true;
}

static void update_animation(Player *player, float dt)
{
    int current_index = player->anim_lookup[player->current];
    if (current_index == -1) {
        return;
    }

    ModelAnimation current = player->anims[current_index];
    bool pushing = player->current == ANIM_PUSH && player->moving;
    bool cranking = player->current == ANIM_CRANK && player->cranking;
    bool sliding = player->current == ANIM_WALK && player->moving && player->path.slide;
    bool climbing = player->current == ANIM_CLIMB && player->moving && player->path_controlled;
    bool frame_driven_by_move = pushing || cranking || sliding || climbing;
    if (!frame_driven_by_move) {
        float rate = (player->current == ANIM_WALK && (!player->moving || player->path_controlled)) ? player->anim_rate : 1.0f;
        player->frame = advance_frame(player->frame, current, dt * rate, anim_loops(player->current));
    }

    if (player->blend >= 1.0f) {
        UpdateModelAnimation(player->model, current, player->frame);
        return;
    }

    ModelAnimation previous = player->anims[player->anim_lookup[player->previous]];
    player->previous_frame = advance_frame(player->previous_frame, previous, dt, anim_loops(player->previous));
    player->blend += dt / BLEND_DURATION;
    if (player->blend > 1.0f) {
        player->blend = 1.0f;
    }
    UpdateModelAnimationEx(player->model, previous, player->previous_frame, current, player->frame, player->blend);
}

static void turn_toward(Player *player, float target, float dt)
{
    float delta = fmodf(target - player->facing_angle + 540.0f, 360.0f) - 180.0f;

    player->facing_angle = fmodf(player->facing_angle + delta * fminf(1.0f, TURN_SPEED * dt) + 360.0f, 360.0f);
}

static void update_fidget(Player *player, bool can_move, float dt)
{
    bool resting = can_move && player_is_idle(player) && !player->cranking && !player->bumping && !player->celebrating
                   && !player->input_held && !player->walking;

    float before = player->idle_time;

    player->idle_time = resting ? player->idle_time + dt : 0.0f;
    player->fidget = 0.0f;
    player->fidget_began = before <= IDLE_FIDGET_DELAY && player->idle_time > IDLE_FIDGET_DELAY;
    if (player->idle_time > IDLE_FIDGET_DELAY) {
        float t = (player->idle_time - IDLE_FIDGET_DELAY) / IDLE_FIDGET_TIME;
        if (t >= 1.0f) {
            player->idle_time = 0.0f;
        } else {
            player->fidget = IDLE_FIDGET_ANGLE * sinf(2.0f * PI * t);
        }
    }
    if (!player->moving) {
        player->hop = 0.0f;
    }
}

static void celebrate_settle(Player *player, float dt)
{
    float ease = 1.0f - expf(-CELEBRATE_EASE * dt);

    player->velocity = (Vector3){0};
    if (player->current == ANIM_VICTORY) {
        player->position.x += ((float)player->x - player->position.x) * ease;
        player->position.z += ((float)player->z - player->position.z) * ease;
    }
}

void player_update(Player *player, Level *level, float camera_yaw, bool can_move)
{
    float dt = GetFrameTime();
    int input_x = can_move ? (int)IsKeyDown(settings_key(ACTION_RIGHT)) - (int)IsKeyDown(settings_key(ACTION_LEFT)) : 0;
    int input_y = can_move ? (int)IsKeyDown(settings_key(ACTION_UP)) - (int)IsKeyDown(settings_key(ACTION_DOWN)) : 0;
    Vector2 want = world_input(camera_yaw, input_x, input_y);
    bool has_input = want.x != 0.0f || want.y != 0.0f;
    bool fresh = has_input && !player->input_held;

    player->input_dir = want;
    player->input_y = input_y;
    player->input_held = has_input;
    player->crank_requested = false;
    player->walking = false;
    turn_toward(player, player->free_turn ? player->turn_goal : player_model_angle(player->dir), dt);
    player->squash -= player->squash * fminf(1.0f, SQUASH_RECOVER * dt);
    update_fidget(player, can_move, dt);
    player->crate_bounce_age += dt;
    player->crate_bounce = player->crate_bounce && player->crate_bounce_age < CRATE_BOUNCE_TIME;
    if (player->celebrating) {
        celebrate_settle(player, dt);
        update_animation(player, dt);
        return;
    }
    if (player->bump_lock > 0.0f) {
        player->bump_lock -= dt;
    }
    player->invulnerable = fmaxf(0.0f, player->invulnerable - dt);
    if (player->knock_time > 0.0f && !player->moving) {
        player->knock_time -= dt;
        player->velocity = (Vector3){ player->knock.x, 0.0f, player->knock.y };
        walk_step(player, level, fminf(dt, MAX_DT));
        sync_cell(player);
        player->velocity = (Vector3){0};
    }
    if (!player->moving && !player->crate_moving && !player->cranking && player->bump_lock <= 0.0f) {
        if (on_ice_floor(level, player)) {
            update_ice(player, level, camera_yaw, input_x, input_y);
        } else {
            update_free(player, level, want, fresh, fminf(dt, MAX_DT));
        }
    }
    float lean_target = (player->moving && player->path.push) ? PUSH_LEAN : 0.0f;
    if (player->moving && player->path.slide && !player->path.push) {
        lean_target = SLIDE_LEAN;
    }
    if (player->moving && player->path_controlled && player->path.points[player->path_index].climbing) {
        lean_target = CLIMB_WALL_OFFSET;
    }
    if (player->cranking) {
        lean_target = CRANK_LEAN;
    }
    float lean_step = fminf(1.0f, LEAN_SPEED * dt);
    player->lean += (lean_target - player->lean) * lean_step;
    if (player->moving && player->path_controlled) {
        advance_controlled(player, dt);
    } else if (player->moving) {
        advance_move(player, dt);
    } else if (player->cranking) {
        player_set_anim(player, ANIM_CRANK);
        sync_crank_frame(player);
    } else if (player->bumping && !bump_finished(player)) {
        player_set_anim(player, player->bump_anim);
    } else {
        player->bumping = false;
        player_set_anim(player, player->walking ? ANIM_WALK : ANIM_IDLE);
        if (player->crate_moving) {
            update_crate_fall(player, dt);
        }
    }
    update_animation(player, dt);
}

static void draw_body(const Player *player, bool with_shadow)
{
    Vector3 position;
    static const float FORWARD_X[4] = { [DIR_NORTH] = 0.0f, [DIR_EAST] = 1.0f, [DIR_SOUTH] = 0.0f, [DIR_WEST] = -1.0f };
    static const float FORWARD_Z[4] = { [DIR_NORTH] = -1.0f, [DIR_EAST] = 0.0f, [DIR_SOUTH] = 1.0f, [DIR_WEST] = 0.0f };
    position.x = player->position.x + FORWARD_X[player->dir] * player->lean;
    position.y = player->position.y - 0.5f;
    float hop = player->hop;
    position.z = player->position.z + FORWARD_Z[player->dir] * player->lean;

    Vector3 axis;
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;

    Vector3 scale;
    scale.x = PLAYER_SCALE * (1.0f + player->squash * 0.5f);
    scale.y = PLAYER_SCALE * (1.0f - player->squash);
    scale.z = PLAYER_SCALE * (1.0f + player->squash * 0.5f);

    bool blink = player->invulnerable > 0.0f && ((int)(player->invulnerable * HURT_BLINK_HZ * 2.0f) & 1);
    Vector3 shadow_position;
    shadow_position.x = position.x;
    /* Between two levels (stairs), lift the shadow onto the tread under Sprout instead of inside the step. */
    float level_y = floorf(player->position.y);
    float rise = player->position.y - level_y;
    shadow_position.y = level_y + ceilf(rise / STAIR_STEP_HEIGHT - 0.01f) * STAIR_STEP_HEIGHT - 0.5f + 0.01f;
    shadow_position.z = position.z;
    Color shadow_color = Fade(BLACK, 0.3f);
    if (with_shadow) {
        DrawCylinder(shadow_position, 0.25f, 0.25f, 0.005f, 16, shadow_color);
    }

    position.y += hop;
    if (blink) {
        return;
    }
    DrawModelEx(player->model, position, axis, player->facing_angle + player->fidget, scale, WHITE);
}

void player_hurt(Player *player, Vector2 away)
{
    if (!player->moving) { /* a bump pose on a ladder or mid-step looks broken */
        start_bump(player);
        player_set_anim(player, ANIM_BUMP_HARD);
        player->bump_anim = ANIM_BUMP_HARD;
        player->bumping = player->anim_lookup[ANIM_BUMP_HARD] != -1;
    }
    player->invulnerable = HURT_INVULNERABLE_TIME;
    if (!player->moving) {
        player->knock = Vector2Scale(away, HURT_KNOCK_SPEED);
        player->knock_time = HURT_KNOCK_TIME;
        player->bump_lock = HURT_KNOCK_TIME;
    }
}

bool player_invulnerable(const Player *player)
{
    return player->invulnerable > 0.0f;
}

void player_draw(const Player *player)
{
    draw_body(player, true);
}

/* Flat translucent Sprout drawn through walls; the normal draw that follows covers the visible part. */
void player_draw_silhouette(const Player *player)
{
    static const Vector4 SILHOUETTE_COLOR = { 0.20f, 0.25f, 0.45f, 0.55f };

    rlDrawRenderBatchActive();
    rlDisableDepthTest();
    rlDisableDepthMask();
    lighting_set_flat(SILHOUETTE_COLOR);
    draw_body(player, false);
    rlDrawRenderBatchActive();
    lighting_set_flat((Vector4){ 0.0f, 0.0f, 0.0f, 0.0f });
    rlEnableDepthMask();
    rlEnableDepthTest();
}

bool player_pushing(const Player *player)
{
    return player->moving && player->path.push && player->push_wait <= 0.0f;
}

void player_board_rocket(Player *player, Vector3 start, Direction dir)
{
    player->celebrating = true;
    player->lean = 0.0f;
    player->dir = dir;
    player->facing_angle = player_model_angle(dir);
    player->position = start;
    player_set_anim(player, ANIM_ROCKET_LAUNCH);
    player->frame = 0.0f;
    player->blend = 1.0f;
}

float player_anim_duration(const Player *player, PlayerAnim anim)
{
    int index = player->anim_lookup[anim];

    return index == -1 ? 0.0f : (float)player->anims[index].keyframeCount / ANIM_FPS;
}
