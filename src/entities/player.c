#include "core/settings.h"
#include "entities/player.h"
#include "render/lighting.h"
#include "raymath.h"
#include "core/sfx.h"
#include "core/camera.h"
#include "render/dust.h"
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
#define CLIMB_SOUND_INTERVAL (1.0f / CLIMB_SPEED)
#define BUMP_HARD_LOCK    1.0f
#define CRATE_FALL_SPEED  5.0f
#define PUSH_LEAN         0.2f
#define LEAN_SPEED        10.0f
#define CRANK_LEAN        (1.0f - PLAYER_SCALE)
#define TURN_SPEED        18.0f
#define WALK_START_FACTOR 0.45f
#define WALK_ACCEL_TIME   0.18f
#define INPUT_BUFFER_ZONE 0.35f
#define EASE_OUT_ZONE     0.45f
#define EASE_OUT_MIN      0.35f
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
    player->cranking = false;
    player->bumping = false;
    player->bump_lock = 0.0f;
    player->just_arrived = false;
    player->facing_angle = player_model_angle(player->dir);
    player->squash = 0.0f;
    player->speed_factor = 1.0f;
    player->slide_thud = false;
    player->slide_puff_timer = 0.0f;
    player->buffer_x = 0;
    player->buffer_y = 0;
    player->windup = 0.0f;
    player->hop = 0.0f;
    player->idle_time = 0.0f;
    player->fidget = 0.0f;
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

static void read_input(const Player *player, int *input_x, int *input_y)
{
    *input_x = 0;
    *input_y = 0;
    if (IsKeyDown(settings_key(ACTION_UP))) {
        *input_y = 1;
    } else if (IsKeyDown(settings_key(ACTION_DOWN))) {
        *input_y = -1;
    } else if (IsKeyDown(settings_key(ACTION_RIGHT))) {
        *input_x = 1;
    } else if (IsKeyDown(settings_key(ACTION_LEFT))) {
        *input_x = -1;
    } else {
        *input_x = player->buffer_x;
        *input_y = player->buffer_y;
    }
}

/* Remembers a key tapped during the last part of a move, so the next move starts right after it. */
static void buffer_input(Player *player)
{
    float done = ((float)player->path_index + player->segment_progress) / (float)player->path.count;

    if (done < 1.0f - INPUT_BUFFER_ZONE) {
        return;
    }
    if (IsKeyPressed(settings_key(ACTION_UP))) {
        player->buffer_x = 0;
        player->buffer_y = 1;
    } else if (IsKeyPressed(settings_key(ACTION_DOWN))) {
        player->buffer_x = 0;
        player->buffer_y = -1;
    } else if (IsKeyPressed(settings_key(ACTION_RIGHT))) {
        player->buffer_x = 1;
        player->buffer_y = 0;
    } else if (IsKeyPressed(settings_key(ACTION_LEFT))) {
        player->buffer_x = -1;
        player->buffer_y = 0;
    }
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
    static const int DX[4] = { [DIR_NORTH] = 0, [DIR_EAST] = 1, [DIR_SOUTH] = 0, [DIR_WEST] = -1 };
    static const int DZ[4] = { [DIR_NORTH] = -1, [DIR_EAST] = 0, [DIR_SOUTH] = 1, [DIR_WEST] = 0 };
    int x = player->x + DX[dir];
    int z = player->z + DZ[dir];
    bool inside = x >= 0 && x < level->width && z >= 0 && z < level->depth;

    if (!inside) {
        return false;
    }
    Cell cell = level->cells[player->y][x][z];
    Direction wheel_side = (dir + 2) % 4;
    return cell.type == BLOCK_CRANK && cell.dir == wheel_side;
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

static void start_bump(Player *player, bool hard)
{
    PlayerAnim anim = hard ? ANIM_BUMP_HARD : ANIM_BUMP;

    player_set_anim(player, anim);
    player->frame = 0.0f;
    player->bump_anim = anim;
    player->bumping = player->anim_lookup[anim] != -1;
    player->bump_lock = (hard && player->bumping) ? BUMP_HARD_LOCK : 0.0f;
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

static float ease_out_factor(const Player *player, float remaining)
{
    int input_x;
    int input_y;
    bool last_segment = player->path_index == player->path.count - 1;

    read_input(player, &input_x, &input_y);
    if (!last_segment || input_x != 0 || input_y != 0 || remaining >= EASE_OUT_ZONE) {
        return 1.0f;
    }
    return EASE_OUT_MIN + (1.0f - EASE_OUT_MIN) * (remaining / EASE_OUT_ZONE);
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

static void try_start_move(Player *player, Level *level, float camera_yaw)
{
    int input_x;
    int input_y;
    bool walked_into = player->just_arrived;

    player->just_arrived = false;
    read_input(player, &input_x, &input_y);
    player->buffer_x = 0;
    player->buffer_y = 0;
    if (input_x == 0 && input_y == 0) {
        return;
    }

    Direction dir = movement_input_direction(camera_yaw, input_x, input_y);
    if (!walked_into && player_is_idle(player) && dir == (Direction)((player->dir + 2) % 4)) {
        player->dir = dir;
        player->bump_lock = TURN_SPOT_TIME; /* quick turn, then the held key moves */
        player->buffer_x = input_x;
        player->buffer_y = input_y;
        return;
    }
    player->dir = dir;
    if (!movement_plan(level, player->x, player->y, player->z, dir, &player->path)) {
        bool fresh_press = IsKeyPressed(settings_key(ACTION_UP)) || IsKeyPressed(settings_key(ACTION_LEFT))
                           || IsKeyPressed(settings_key(ACTION_DOWN)) || IsKeyPressed(settings_key(ACTION_RIGHT));
        player->crank_requested = (fresh_press || walked_into) && facing_crank(player, level, dir);
        bool already_bumping = player->bumping && !bump_finished(player);
        if ((fresh_press || walked_into) && !player->crank_requested && !already_bumping) {
            sfx_play(SFX_BUMP);
            start_bump(player, walked_into);
        }
        return;
    }
    if (player->path.push) {
        GridPos from = player->path.crate_from;
        player->crate_cell = level->cells[from.y][from.x][from.z];
        player->crate_position.x = (float)from.x;
        player->crate_position.y = (float)from.y;
        player->crate_position.z = (float)from.z;
        player->crate_moving = true;
        movement_apply(level, &player->path);
        if (!player->was_pushing) {
            player->push_wait = push_start_duration(player);
            sfx_play(SFX_PUSH_START);
        }
    } else if (!path_climbs(&player->path)) {
        sfx_play(SFX_STEP);
    }
    player->climb_sound_timer = 0.0f;
    player->slide_thud = slide_ends_on_wall(level, &player->path, dir);
    player->slide_puff_timer = 0.0f;
    if (!walked_into) {
        player->speed_factor = WALK_START_FACTOR;
        player->windup = (player->path.push || player->path.slide) ? 0.0f : WINDUP_TIME;
        if (player->path.slide) {
            dust_spawn_snow(feet_position(player), SLIDE_START_PUFFS);
        } else if (!player->path.push) {
            dust_spawn(feet_position(player), DUST_STEP_PUFFS);
        }
    }
    player->moving = true;
    player->bumping = false;
    player->path_index = 0;
    player->segment_start = player->position;
    player->segment_progress = 0.0f;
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

static void play_climb_sound(Player *player, float dt)
{
    player->climb_sound_timer -= dt;
    if (player->climb_sound_timer <= 0.0f) {
        sfx_play(SFX_CLIMB);
        player->climb_sound_timer = CLIMB_SOUND_INTERVAL;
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
    buffer_input(player);
    PlayerAnim anim = ANIM_WALK;
    if (target.climbing) {
        anim = ANIM_CLIMB;
        play_climb_sound(player, dt);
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
    } else if (!target.climbing && !player->path.push) {
        player->speed_factor = fminf(1.0f, player->speed_factor + dt / WALK_ACCEL_TIME);
        speed *= player->speed_factor * ease_out_factor(player, (1.0f - player->segment_progress) * length);
    }
    if (length > 0.0f) {
        player->segment_progress += speed * dt / length;
    } else {
        player->segment_progress = 1.0f;
    }

    if (anim == ANIM_PUSH) {
        sync_push_frame(player);
    }
    if (player->segment_progress < 1.0f) {
        player->position = Vector3Lerp(player->segment_start, target.position, player->segment_progress);
        if (player->crate_moving) {
            GridPos from = player->path.crate_from;
            Vector3 crate_from = { (float)from.x, (float)from.y, (float)from.z };
            player->crate_position = Vector3Lerp(crate_from, crate_first_cell(&player->path), player->segment_progress);
        }
        return;
    }
    player->position = target.position;
    player->segment_start = target.position;
    player->segment_progress = 0.0f;
    player->path_index++;
    if (player->path_index >= player->path.count) {
        player->moving = false;
        player->was_pushing = player->path.push;
        player->just_arrived = true;
        finish_crate_slide(player);
        if (player->path.slide) {
            dust_spawn_snow(feet_position(player), SLIDE_STOP_PUFFS);
            if (player->slide_thud) {
                sfx_play(SFX_BUMP);
                player->squash = SLIDE_THUD_SQUASH;
            }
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
    bool frame_driven_by_move = pushing || cranking || sliding;
    if (!frame_driven_by_move) {
        player->frame = advance_frame(player->frame, current, dt, anim_loops(player->current));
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

    player->facing_angle += delta * fminf(1.0f, TURN_SPEED * dt);
}

static void update_fidget(Player *player, bool can_move, float dt)
{
    bool resting = can_move && player_is_idle(player) && !player->cranking && !player->bumping && !player->celebrating;

    player->idle_time = resting ? player->idle_time + dt : 0.0f;
    player->fidget = 0.0f;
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
        player->windup = 0.0f;
    }
}

void player_update(Player *player, Level *level, float camera_yaw, bool can_move)
{
    float dt = GetFrameTime();

    player->crank_requested = false;
    turn_toward(player, player_model_angle(player->dir), dt);
    player->squash -= player->squash * fminf(1.0f, SQUASH_RECOVER * dt);
    update_fidget(player, can_move, dt);
    player->crate_bounce_age += dt;
    player->crate_bounce = player->crate_bounce && player->crate_bounce_age < CRATE_BOUNCE_TIME;
    if (player->celebrating) {
        update_animation(player, dt);
        return;
    }
    if (player->bump_lock > 0.0f) {
        player->bump_lock -= dt;
    }
    if (!can_move) {
        player->buffer_x = 0;
        player->buffer_y = 0;
    }
    if (can_move && !player->moving && !player->crate_moving && player->bump_lock <= 0.0f) {
        try_start_move(player, level, camera_yaw);
        if (!player->moving) {
            player->was_pushing = false;
        }
    }
    float lean_target = (player->moving && player->path.push) ? PUSH_LEAN : 0.0f;
    if (player->moving && player->path.slide && !player->path.push) {
        lean_target = SLIDE_LEAN;
    }
    if (player->cranking) {
        lean_target = CRANK_LEAN;
    }
    float lean_step = fminf(1.0f, LEAN_SPEED * dt);
    player->lean += (lean_target - player->lean) * lean_step;
    if (player->moving) {
        advance_move(player, dt);
    } else if (player->cranking) {
        player_set_anim(player, ANIM_CRANK);
        sync_crank_frame(player);
    } else if (player->bumping && !bump_finished(player)) {
        player_set_anim(player, player->bump_anim);
    } else {
        player->bumping = false;
        player_set_anim(player, ANIM_IDLE);
        if (player->crate_moving) {
            update_crate_fall(player, dt);
        }
    }
    update_animation(player, dt);
}

void player_draw(const Player *player)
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

    Vector3 shadow_position;
    shadow_position.x = position.x;
    shadow_position.y = position.y + 0.01f;
    shadow_position.z = position.z;
    Color shadow_color = Fade(BLACK, 0.3f);
    DrawCylinder(shadow_position, 0.25f, 0.25f, 0.005f, 16, shadow_color);

    position.y += hop;
    DrawModelEx(player->model, position, axis, player->facing_angle + player->fidget, scale, WHITE);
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
