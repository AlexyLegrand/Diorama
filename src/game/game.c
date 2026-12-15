#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raylib.h"
#include "raymath.h"
#include "game/game.h"
#include "game/game_internal.h"
#include "core/settings.h"
#include "render/block_render.h"
#include "render/lighting.h"
#include "render/vegetation.h"
#include "render/island_base.h"
#include "render/switch_render.h"
#include "render/burr_render.h"
#include "render/petal.h"
#include "entities/burr.h"
#include "world/switches.h"
#include "render/title_logo.h"
#include "render/rocket.h"
#include "render/collectible.h"
#include "render/dust.h"
#include "render/snow.h"
#include "render/postfx.h"
#include "render/shadow.h"
#include "render/dressing.h"
#include "render/island_base.h"
#include "core/sfx.h"
#include "ui/ui.h"
#include "ui/settings_menu.h"

#define SKY_PATH_MAX 96

static const char *WORLDS_PATH = "levels/worlds.txt";
static const char *TITLE_SCENE_PATH = "levels/title.txt";
static const char *MENU_MUSIC_PATH = "assets/music/world/diorama_ambiance.wav";
static const char *WORLD_MUSIC_PATH = "assets/music/world/diorama_ambiance_version_longue.wav";
static const char *WIND_PATH = "assets/music/world/ambience_wind.mp3";
static const float WIND_VOLUME = 0.4f;
static const float ROCKET_BOARD_DISTANCE = 0.7f;
static const int LIVES_START = 3;
static const float CAMERA_FOLLOW_WEIGHT = 0.35f;
static const float VICTORY_FOLLOW_WEIGHT = 0.85f;
static const float VICTORY_ZOOM = 0.65f;
static const float VICTORY_HITSTOP = 0.08f;
static const float BURR_HITSTOP = 0.08f;
#define PETAL_CHAIN_WINDOW 0.6   /* seconds between pickups that keep the chime climbing */
#define PETAL_CHAIN_MAX    12    /* semitones */
static const float CHALLENGE_SFX_DELAY = 1.4f;
static const float BURR_MAX_DT = 0.033f;
#define BURR_POOF_PUFFS 6
static const float FIRST_BIRD_DELAY = 6.0f;
static const float SEED_HEARING_DISTANCE = 6.0f;
static const float SEED_SHIMMER_VOLUME = 0.6f;
static const int BIRD_DELAY_MIN = 8;
static const int BIRD_DELAY_MAX = 18;
static const float CAMERA_FOLLOW_SPEED = 3.0f;
static const float CAMERA_CLOSE_DISTANCE = 8.0f;
static const float CAMERA_CLOSE_LIFT = 0.35f;
static const float CAMERA_CLOSE_FOLLOW_SPEED = 4.0f;
static const float CAMERA_INTRO_HOLD = 1.2f;
static const float OVERVIEW_BASE_SHARE = 0.4f; /* full base depth made the island too small */
static const double ENTRANCE_SOUND_COOLDOWN = 0.5;
static const float FADE_OUT_DURATION = 0.7f;
static const float FADE_HOLD_DURATION = 0.4f;
static const float FADE_IN_DURATION = 0.8f;
static const float TITLE_YAW = 90.0f * DEG2RAD;
static const float TITLE_SWAY_ANGLE = 12.0f * DEG2RAD;
static const float TITLE_SWAY_SPEED = 0.25f;
static const float TITLE_PITCH = 22.0f * DEG2RAD;
static const float TITLE_TARGET_RAISE = 0.6f;
static const float TITLE_CAMERA_DISTANCE = 7.0f;
static const MenuAnchor TITLE_MENU_ANCHOR = MENU_ANCHOR_LEFT;

static const float MENU_PILL_SATURATION = 0.55f;
static const float MENU_PILL_VALUE = 0.72f;

static const char *SNOW_WORLD_DIR = "world_2";

static bool start_level(const char *path, Level *level, Player *player, OrbitCamera *orbit, CrankAnim *crank)
{
    Level loaded;

    if (!level_load(&loaded, path)) {
        return false;
    }
    *level = loaded;
    player_place(player, level->start_x, level->start_y, level->start_z);
    orbit->target = level_center(level);
    dust_clear();
    orbit_camera_fit(orbit, (Vector3){ (float)level->width, (float)level->height, (float)level->depth });
    block_render_reward_reset();
    crank->active = false;
    return true;
}

static bool start_world_path(Game *g, const char *path, bool is_map);

/* Sprout's logical cell for the switches and pickups (the rounded position while sliding). */
static GridPos player_cell(const Game *g)
{
    bool sliding = g->player.moving && g->player.path.slide;

    return (GridPos){ sliding ? (int)roundf(g->player.position.x) : g->player.x, g->player.y,
                      sliding ? (int)roundf(g->player.position.z) : g->player.z };
}

static GridPos blocked_cells[LEVEL_MAX_ENEMIES * 2];
static int blocked_count;

/* Burr cells refuse pushed crates and turning platforms; cleared again at the end of the frame. */
static void set_burr_blocks(Game *g, bool on)
{
    for (int i = 0; i < blocked_count; i++) {
        GridPos c = blocked_cells[i];
        g->level.crate_blocked[c.y][c.x][c.z] = false;
    }
    blocked_count = on ? burrs_cells(blocked_cells, LEVEL_MAX_ENEMIES * 2) : 0;
    for (int i = 0; i < blocked_count; i++) {
        GridPos c = blocked_cells[i];
        g->level.crate_blocked[c.y][c.x][c.z] = true;
    }
}

static void init_switches(Game *g)
{
    GridPos cell = player_cell(g);
    GridPos burr_cells[LEVEL_MAX_ENEMIES * 2];

    blocked_count = 0;
    burrs_reset(&g->level);
    g->hits = 0;
    g->cranks = 0;
    g->level_time = 0.0f;
    g->petals_taken = 0u;
    g->petals_run = 0;
    g->petal_chain = 0;
    g->petal_chain_at = -1000.0;
    g->petal_hud_at = -1000.0;
    g->challenge_result = 0;
    g->challenge_sfx_due = false;
    switches_apply(&g->level, cell, burr_cells, burrs_cells(burr_cells, LEVEL_MAX_ENEMIES * 2));
    g->plates_pressed = switches_pressed(&g->level, cell);
    switch_render_reset(&g->level);
}

static void update_switches(Game *g)
{
    GridPos cell = player_cell(g);
    GridPos burr_cells[LEVEL_MAX_ENEMIES * 2 + PATH_MAX_POINTS];
    bool pressed = switches_pressed(&g->level, cell);
    int occupied = burrs_cells(burr_cells, LEVEL_MAX_ENEMIES * 2);

    if (g->player.moving && g->player.path_controlled) {
        /* Sprout hangs on a ladder or stairs: the cells of the whole move stay taken, like the solver's atomic move. */
        for (int i = 0; i < g->player.path.count; i++) {
            Vector3 p = g->player.path.points[i].position;
            burr_cells[occupied++] = (GridPos){ (int)floorf(p.x + 0.5f), (int)floorf(p.y + 0.5f), (int)floorf(p.z + 0.5f) };
        }
    }
    if (switches_apply(&g->level, cell, burr_cells, occupied)) {
        sfx_play(SFX_BLOCK_MOVE);
    }
    if (pressed != g->plates_pressed) {
        sfx_play(pressed ? SFX_PLATE_DOWN : SFX_PLATE_UP);
    }
    g->plates_pressed = pressed;
    if (switch_render_update(&g->level, cell, GetFrameTime())) {
        camera_shake();
    }
}

static bool start_world_level(Game *g, int level)
{
    char path[WORLD_PATH_MAX];

    world_level_path(&g->worlds[g->world], level, path, sizeof(path));
    return start_world_path(g, path, level == WORLD_MAP);
}

static bool start_world_path(Game *g, const char *path, bool is_map)
{
    (void)is_map;
    if (!start_level(path, &g->level, &g->player, &g->orbit, &g->crank)) {
        return false;
    }
    g->level_collected = 0u;
    Vector3 min;
    Vector3 max;

    level_bounds(&g->level, &min, &max);
    min.y -= ISLAND_BASE_DEPTH * OVERVIEW_BASE_SHARE; /* the overview frames part of the island base */
    orbit_camera_fit_bounds(&g->orbit, min, max);
    g->camera_distance = g->orbit.distance;
    g->camera_intro = CAMERA_INTRO_HOLD;
    g->lives = LIVES_START;
    init_switches(g);
    return true;
}

static void place_rockets(Game *g)
{
    GridPos pads[2] = { g->level.portal_next, g->level.portal_prev };
    bool shown[2] = { game_rocket_next(g), game_rocket_prev(g) };

    for (int i = 0; i < 2; i++) {
        if (shown[i]) {
            g->level.cells[pads[i].y][pads[i].x][pads[i].z] = (Cell){ BLOCK_PROP, DIR_NORTH };
        }
    }
}

static bool enter_map(Game *g, int entrance)
{
    if (!start_world_level(g, WORLD_MAP)) {
        return false;
    }
    place_rockets(g);
    if (entrance < g->level.entrance_count) {
        GridPos spot = g->level.entrances[entrance];
        player_place(&g->player, spot.x, spot.y, spot.z);
    }
    return true;
}

static bool player_at(const Player *player, GridPos cell)
{
    return player_is_idle(player) && cell.x == player->x && cell.y == player->y && cell.z == player->z;
}

static int entrance_under(const Player *player, const Level *map)
{
    for (int i = 0; i < map->entrance_count; i++) {
        if (player_at(player, map->entrances[i])) {
            return i;
        }
    }
    return -1;
}

static bool beside(const Player *player, GridPos pad, Direction *toward)
{
    int dx = pad.x - player->x;
    int dz = pad.z - player->z;

    if (!player_is_idle(player) || pad.y != player->y || abs(dx) + abs(dz) != 1) {
        return false;
    }
    *toward = dx > 0 ? DIR_EAST : dx < 0 ? DIR_WEST : dz > 0 ? DIR_SOUTH : DIR_NORTH;
    return true;
}

static int portal_near(const Game *g, Direction *toward)
{
    const Level *map = &g->level;

    if (game_rocket_next(g) && beside(&g->player, map->portal_next, toward)) {
        return 1;
    }
    if (!game_rocket_next(g) && map->has_portal_next && player_at(&g->player, map->portal_next)) {
        return 1;
    }
    if (game_rocket_prev(g) && beside(&g->player, map->portal_prev, toward)) {
        return -1;
    }
    return 0;
}

static void place_beside(Game *g, GridPos pad)
{
    static const int DX[4] = { 0, 1, 0, -1 };
    static const int DZ[4] = { 1, 0, -1, 0 };
    const Level *map = &g->level;

    for (int i = 0; i < 4; i++) {
        int x = pad.x + DX[i];
        int z = pad.z + DZ[i];
        bool inside = x >= 0 && x < map->width && z >= 0 && z < map->depth && pad.y > 0;
        if (inside && map->cells[pad.y][x][z].type == BLOCK_EMPTY
            && BLOCK_INFO[map->cells[pad.y - 1][x][z].type].walkable_on) {
            player_place(&g->player, x, pad.y, z);
            return;
        }
    }
}

static bool player_on_reward(const Player *player, const Level *level)
{
    BlockType type = level->cells[player->y][player->x][player->z].type;

    return type == BLOCK_STAR && player_is_idle(player);
}

static bool load_backdrop(Backdrop *backdrop, const char *level_path)
{
    char path[SKY_PATH_MAX];
    const char *dot = strrchr(level_path, '.');
    int stem = (dot != NULL) ? (int)(dot - level_path) : (int)strlen(level_path);

    snprintf(path, sizeof(path), "%.*s.sky", stem, level_path);
    return backdrop_load(backdrop, path);
}

static void collect_under_player(Game *g)
{
    bool sliding = g->player.moving && g->player.path.slide;
    if (g->state != STATE_PLAYING || (!player_is_idle(&g->player) && !sliding)) {
        return;
    }
    /* A slide crosses several cells: test the cell under the interpolated position. */
    int px = sliding ? (int)roundf(g->player.position.x) : g->player.x;
    int pz = sliding ? (int)roundf(g->player.position.z) : g->player.z;
    for (int i = 0; i < g->level.collectible_count; i++) {
        GridPos c = g->level.collectibles[i];
        bool here = c.x == px && c.y == g->player.y && c.z == pz;
        if (!here || (g->level_collected >> i) & 1u) {
            continue;
        }
        g->level_collected |= 1u << i;
        g->collect_times[i] = GetTime();
        sfx_play(SFX_COLLECTIBLE);
        ui_portrait_play(PORTRAIT_HAPPY);
        if (!progress_has_collectible(&g->progress, g->world, g->level_index, i)) {
            progress_collect(&g->progress, g->world, g->level_index, i);
            progress_save(&g->progress);
        }
    }
    for (int i = 0; i < g->level.petal_count; i++) {
        GridPos c = g->level.petals[i];
        if (c.x != px || c.y != g->player.y || c.z != pz || (g->petals_taken >> i) & 1u) {
            continue;
        }
        double now = GetTime();
        g->petals_taken |= (uint64_t)1 << i;
        g->petals_run++;
        g->petal_times[i] = now;
        g->petal_hud_at = now;
        g->petal_chain = now - g->petal_chain_at < PETAL_CHAIN_WINDOW ? (g->petal_chain < PETAL_CHAIN_MAX ? g->petal_chain + 1 : PETAL_CHAIN_MAX) : 0;
        g->petal_chain_at = now;
        sfx_play_pitch(SFX_PETAL, powf(2.0f, (float)g->petal_chain / 12.0f));
    }
}

/* Close view: follow Sprout at CAMERA_CLOSE_DISTANCE (never farther than the overview). Overview: whole diorama. */
static void apply_camera_view(Game *g)
{
    float close = fminf(CAMERA_CLOSE_DISTANCE, g->camera_distance);

    orbit_camera_set_goal(&g->orbit, g->camera_close ? close : g->camera_distance);
}

static bool movement_key_down(void)
{
    return IsKeyDown(settings_key(ACTION_UP)) || IsKeyDown(settings_key(ACTION_DOWN))
           || IsKeyDown(settings_key(ACTION_LEFT)) || IsKeyDown(settings_key(ACTION_RIGHT));
}

static void follow_player(Game *g)
{
    bool won = g->state == STATE_WON;
    bool intro = g->camera_intro > 0.0f && !won;
    Vector3 center = level_center(&g->level);
    Vector3 close_target = Vector3Add(g->player.position, (Vector3){ 0.0f, CAMERA_CLOSE_LIFT, 0.0f });
    Vector3 wanted = Vector3Lerp(center, g->player.position, won ? VICTORY_FOLLOW_WEIGHT : CAMERA_FOLLOW_WEIGHT);
    float speed = CAMERA_FOLLOW_SPEED;

    if (intro) {
        g->camera_intro -= GetFrameTime();
        if (movement_key_down()) {
            g->camera_intro = 0.0f;
        }
        wanted = center;
        if (g->camera_intro <= 0.0f) {
            apply_camera_view(g);
        }
    } else if (g->camera_close && !won) {
        wanted = close_target;
        speed = CAMERA_CLOSE_FOLLOW_SPEED;
    }
    float t = 1.0f - expf(-speed * GetFrameTime());

    g->orbit.target = Vector3Lerp(g->orbit.target, wanted, t);
    if (won) {
        g->orbit.distance = Lerp(g->orbit.distance, fmaxf(CAMERA_DISTANCE_MIN, g->orbit.distance_goal * VICTORY_ZOOM), t);
    }
}

static void toggle_camera_view(Game *g)
{
    g->camera_close = !g->camera_close;
    g->camera_intro = 0.0f;
    apply_camera_view(g);
    sfx_play(SFX_UI_MOVE);
}

static void hurt_player(Game *g)
{
    int count;
    const Burr *list = burrs_list(&count);
    Vector2 away = { 0.0f, 1.0f };

    for (int i = 0; i < count; i++) {
        Vector3 p = burr_position(&list[i]);
        float dx = g->player.position.x - p.x;
        float dz = g->player.position.z - p.z;
        if (list[i].alive && fabsf(dx) + fabsf(dz) < BURR_HIT_RADIUS * 1.5f) {
            away = fabsf(dx) > fabsf(dz) ? (Vector2){ dx < 0.0f ? -1.0f : 1.0f, 0.0f } : (Vector2){ 0.0f, dz < 0.0f ? -1.0f : 1.0f };
        }
    }
    player_hurt(&g->player, away);
    burrs_turn_from(g->player.position);
    g->hitstop = BURR_HITSTOP;
    g->hits++;
    camera_shake();
    sfx_play(SFX_HURT);
    ui_portrait_play(PORTRAIT_HURT);
    game_lose_life(g);
}

static void update_burrs(Game *g)
{
    int events = burrs_update(&g->level, fminf(GetFrameTime(), BURR_MAX_DT), g->player.crate_moving);
    int count;
    const Burr *list = burrs_list(&count);

    if (events & BURR_EVENT_TURN) {
        sfx_play(SFX_BURR_TURN);
    }
    if (events & BURR_EVENT_POOF) {
        sfx_play(SFX_BURR_POOF);
        for (int i = 0; i < count; i++) {
            if (!list[i].alive && list[i].poof == 0.0f) {
                dust_spawn((Vector3){ (float)list[i].cell.x, (float)list[i].cell.y - 0.5f, (float)list[i].cell.z }, BURR_POOF_PUFFS);
            }
        }
    }
    if (g->state == STATE_PLAYING && !player_invulnerable(&g->player) && burrs_hit(g->player.position)) {
        hurt_player(g);
    }
}

/* Victory bookkeeping: best petal count and the bonus challenge (saved on every clear). */
static void finish_level(Game *g)
{
    Challenge challenge = g->challenges[g->level_index];
    RunStats run = { g->petals_run, g->level.petal_count, g->hits, g->player.pushes, g->cranks, g->level_time };

    g->first_clear = !g->progress.completed[g->world][g->level_index];
    progress_set_petals(&g->progress, g->world, g->level_index, g->petals_run);
    if (challenge.type != CHALLENGE_NONE) {
        g->challenge_result = challenge_met(challenge, &run) ? 1 : 2;
        if (g->challenge_result == 1) {
            progress_complete_challenge(&g->progress, g->world, g->level_index);
            g->challenge_sfx_due = true;
        }
    }
    progress_save(&g->progress);
}

static void update_world(Game *g)
{
    if (g->state != STATE_WON && !g->launching && IsKeyPressed(settings_key(ACTION_CAMERA_VIEW))) {
        toggle_camera_view(g);
    }
    if (g->state != STATE_WON) {
        orbit_camera_update(&g->orbit);
    }
    float camera_yaw = orbit_camera_snapped_yaw(&g->orbit);
    if (g->state == STATE_PLAYING && g->camera_intro <= 0.0f) {
        g->level_time += GetFrameTime();
    }
    set_burr_blocks(g, false);
    if (g->state != STATE_WON) {
        update_burrs(g);
    }
    set_burr_blocks(g, true);
    player_update(&g->player, &g->level, camera_yaw, !g->crank.active);
    update_switches(g);
    if (g->player.fidget_began) {
        ui_portrait_play(PORTRAIT_WAVE);
    }
    follow_player(g);
    dust_update(GetFrameTime());
    if (g->player.crank_requested) {
        GridPos player_cell = { g->player.x, g->player.y, g->player.z };
        if (crank_start(&g->crank, &g->level, player_cell)) {
            g->cranks++;
            sfx_play(SFX_CRANK);
            sfx_play(SFX_CRANK_TURN);
        } else {
            sfx_play(SFX_BUMP);
        }
    }
    bool was_cranking = g->crank.active;
    crank_update(&g->crank);
    if (was_cranking && !g->crank.active) {
        sfx_play(SFX_PLATFORM_STOP);
        camera_shake();
    }
    player_set_crank(&g->player, g->crank.active, g->crank.progress);
    if (g->state == STATE_PLAYING && player_on_reward(&g->player, &g->level)) {
        finish_level(g);
        g->state = STATE_WON;
        g->win_time = GetTime();
        g->hitstop = VICTORY_HITSTOP;
        player_celebrate(&g->player, camera_yaw);
        block_render_reward_collect();
        sfx_play(SFX_VICTORY);
        sfx_play(SFX_SEED_COLLECT);
        ui_portrait_play(PORTRAIT_HAPPY);
    }
    collect_under_player(g);
    if (g->challenge_sfx_due && g->state == STATE_WON && GetTime() - g->win_time > CHALLENGE_SFX_DELAY) {
        g->challenge_sfx_due = false;
        sfx_play(SFX_CHALLENGE);
    }
    if (g->state == STATE_WON && block_render_reward_collected()) {
        g->level.cells[g->player.y][g->player.x][g->player.z].type = BLOCK_EMPTY;
    }
    set_burr_blocks(g, false);
}

static void unload_assets(void)
{
    title_logo_unload();
    ui_unload_font();
    ui_unload_hud();
    rocket_unload();
    collectible_unload();
    petal_unload();
    postfx_unload();
    snow_unload();
    shadow_unload();
    dressing_unload();
    island_base_unload();
    switch_render_unload();
    burr_render_unload();
    sfx_unload();
    backdrop_assets_unload();
    vegetation_unload();
    block_render_unload();
    lighting_unload();
}

static void unload_music(Music *music)
{
    if (IsMusicValid(*music)) {
        UnloadMusicStream(*music);
    }
    *music = (Music){0};
}

static void load_world_scenery(Game *g)
{
    const WorldInfo *world = &g->worlds[g->world];
    char path[WORLD_PATH_MAX];

    world_level_path(world, WORLD_MAP, path, sizeof(path));
    load_backdrop(&g->map_sky, path);
    for (int i = 0; i < g->level_count; i++) {
        world_level_path(world, i, path, sizeof(path));
        load_backdrop(&g->level_skies[i], path);
    }
}

static void reload_world_assets(Game *g, const char *dir)
{
    if (strcmp(g->assets_world, dir) == 0) {
        return;
    }
    backdrop_assets_unload();
    vegetation_unload();
    dressing_unload();
    block_render_unload();
    switch_render_unload();
    block_render_load(dir);
    switch_render_load(dir);
    dressing_load(dir);
    vegetation_load(dir);
    backdrop_assets_load(dir);
    sfx_set_snow_steps(strcmp(dir, SNOW_WORLD_DIR) == 0);
    snprintf(g->assets_world, sizeof(g->assets_world), "%s", dir);
}

bool load_world(Game *g, int index)
{
    int previous = g->world;

    g->world = index;
    if (!start_world_level(g, WORLD_MAP) || g->level.entrance_count == 0) {
        TraceLog(LOG_ERROR, "WORLDS: map of world '%s' is missing or has no level entrance", g->worlds[index].dir);
        g->world = previous;
        return false;
    }
    g->level_count = g->level.entrance_count;
    challenges_load(&g->worlds[index], g->challenges);
    place_rockets(g);
    collectible_set_hue(game_world_hue(g));
    ui_set_collectible_hue(game_world_hue(g));
    reload_world_assets(g, g->worlds[index].dir);
    load_world_scenery(g);
    g->progress.world = index;
    progress_save(&g->progress);
    return true;
}

static int saved_world(const Game *g)
{
    int world = g->progress.world;

    return (world >= 0 && world < g->world_count) ? world : 0;
}

static void sway_title_camera(Game *g)
{
    g->title_orbit.yaw = TITLE_YAW + sinf((float)GetTime() * TITLE_SWAY_SPEED) * TITLE_SWAY_ANGLE;
}

bool game_init(Game *g)
{
    g->camera_close = true;
    lighting_load();
    block_render_load(NULL);
    switch_render_load(NULL);
    burr_render_load();
    title_logo_load();
    ui_load_font();
    ui_load_hud();
    rocket_load();
    collectible_load();
    petal_load();
    postfx_load();
    snow_load();
    shadow_load();
    dressing_load(NULL);
    sfx_load();
    vegetation_load(NULL);
    backdrop_assets_load(NULL);
    progress_load(&g->progress);
    g->world_count = worlds_load(g->worlds, WORLD_MAX, WORLDS_PATH);
    /* shortcut: init loads default assets; valid while the first world has no assets/worlds folder */
    snprintf(g->assets_world, sizeof(g->assets_world), "%s", g->world_count > 0 ? g->worlds[0].dir : "");
    if (g->world_count == 0 || !level_load(&g->title_scene, TITLE_SCENE_PATH)) {
        TraceLog(LOG_ERROR, "GAME: %s and %s must load", WORLDS_PATH, TITLE_SCENE_PATH);
        unload_assets();
        return false;
    }
    Level *t = &g->title_scene;
    g->player = player_load(t->start_x, t->start_y, t->start_z, DIR_SOUTH);
    g->orbit = orbit_camera_init(level_center(t));
    if (!load_world(g, saved_world(g)) && !load_world(g, 0)) {
        player_unload(&g->player);
        unload_assets();
        return false;
    }
    load_backdrop(&g->title_sky, TITLE_SCENE_PATH);
    g->title_player = player_load(t->start_x, t->start_y, t->start_z, DIR_SOUTH);
    g->title_orbit = orbit_camera_init(level_center(t));
    g->title_orbit.distance = TITLE_CAMERA_DISTANCE;
    g->title_orbit.distance_goal = TITLE_CAMERA_DISTANCE;
    g->title_orbit.pitch = TITLE_PITCH;
    g->title_orbit.target.y += TITLE_TARGET_RAISE;
    sway_title_camera(g);
    g->state = STATE_TITLE;
    g->menu_selected = 0;
    g->settings_waiting = NOT_WAITING;
    g->menu_music = LoadMusicStream(MENU_MUSIC_PATH);
    g->bird_timer = FIRST_BIRD_DELAY;
    g->world_music = LoadMusicStream(WORLD_MUSIC_PATH);
    g->wind = LoadMusicStream(WIND_PATH);
    g->entrance_sound_time = -ENTRANCE_SOUND_COOLDOWN;
    return true;
}

const bool *game_completed(const Game *g)
{
    return g->progress.completed[g->world];
}

bool game_world_done(const Game *g)
{
    for (int i = 0; i < g->level_count; i++) {
        if (!g->progress.completed[g->world][i]) {
            return false;
        }
    }
    return true;
}

void begin_transition(Game *g, GameState next_state, int next_level)
{
    g->transition = TRANSITION_OUT;
    g->transition_time = 0.0f;
    g->next_state = next_state;
    g->next_level = next_level;
    g->next_world = g->world;
    sfx_play(SFX_UI_TRANSITION);
}

static void begin_world_transition(Game *g, int next_world)
{
    begin_transition(g, STATE_MAP, -1);
    g->next_world = next_world;
}

static void apply_world_change(Game *g)
{
    g->launching = false;
    g->launch_done = false;
    bool forward = g->next_world > g->world;

    if (!load_world(g, g->next_world)) {
        return;
    }
    if (forward && g->level.has_portal_prev) {
        place_beside(g, g->level.portal_prev);
    } else if (!forward && g->level.has_portal_next) {
        place_beside(g, g->level.portal_next);
    }
    g->state = STATE_MAP;
    ui_title_card_start(world_name(&g->worlds[g->world]), 0);
}

/* Level title card; the challenge line appears once the level was cleared (Toad style). */
static void show_level_card(Game *g, int level)
{
    Challenge goal = g->challenges[level];

    ui_title_card_start(world_name(&g->worlds[g->world]), level + 1);
    if (goal.type != CHALLENGE_NONE && g->progress.completed[g->world][level]) {
        ui_title_card_set_challenge(challenge_text(goal));
    }
}

static void apply_transition(Game *g)
{
    if (g->next_world != g->world) {
        apply_world_change(g);
    } else if (g->next_state == STATE_PLAYING) {
        if (start_world_level(g, g->next_level)) {
            g->level_index = g->next_level;
            show_level_card(g, g->level_index);
            g->state = STATE_PLAYING;
        }
    } else if (g->next_state == STATE_MAP && g->state != STATE_TITLE) {
        if (enter_map(g, g->level_index)) {
            ui_title_card_start(world_name(&g->worlds[g->world]), 0);
            g->state = STATE_MAP;
        }
    } else {
        if (g->next_state == STATE_MAP) {
            ui_title_card_start(world_name(&g->worlds[g->world]), 0);
        }
        g->state = g->next_state;
    }
}

static void update_transition(Game *g)
{
    static const float durations[] = {
        [TRANSITION_OUT] = FADE_OUT_DURATION,
        [TRANSITION_HOLD] = FADE_HOLD_DURATION,
        [TRANSITION_IN] = FADE_IN_DURATION,
    };

    g->transition_time += GetFrameTime();
    if (g->transition_time < durations[g->transition]) {
        return;
    }
    g->transition_time = 0.0f;
    if (g->transition == TRANSITION_OUT) {
        apply_transition(g);
        g->transition = TRANSITION_HOLD;
    } else if (g->transition == TRANSITION_HOLD) {
        g->transition = TRANSITION_IN;
    } else {
        g->transition = TRANSITION_NONE;
    }
}

static float smoothstep(float t)
{
    t = (t < 0.0f) ? 0.0f : (t > 1.0f) ? 1.0f : t;
    return t * t * (3.0f - 2.0f * t);
}

float game_fade(const Game *g)
{
    switch (g->transition) {
    case TRANSITION_OUT:
        return smoothstep(g->transition_time / FADE_OUT_DURATION);
    case TRANSITION_HOLD:
        return 1.0f;
    case TRANSITION_IN:
        return 1.0f - smoothstep(g->transition_time / FADE_IN_DURATION);
    default:
        return 0.0f;
    }
}

static void start_rocket_launch(Game *g, GridPos pad, Direction dir, int target_world)
{
    static const float FORWARD_X[4] = { [DIR_NORTH] = 0.0f, [DIR_EAST] = 1.0f, [DIR_SOUTH] = 0.0f, [DIR_WEST] = -1.0f };
    static const float FORWARD_Z[4] = { [DIR_NORTH] = -1.0f, [DIR_EAST] = 0.0f, [DIR_SOUTH] = 1.0f, [DIR_WEST] = 0.0f };
    Vector3 start = {
        pad.x - FORWARD_X[dir] * ROCKET_BOARD_DISTANCE,
        (float)pad.y,
        pad.z - FORWARD_Z[dir] * ROCKET_BOARD_DISTANCE,
    };

    player_board_rocket(&g->player, start, dir);
    sfx_play(SFX_ROCKET_LAUNCH);
    g->launching = true;
    g->launch_done = false;
    g->launch_time = 0.0f;
    g->launch_dir = dir;
    g->launch_pad = pad;
    g->launch_target = target_world;
}

static void update_rocket_launch(Game *g)
{
    update_world(g);
    g->launch_time += GetFrameTime();
    float duration = fmaxf(rocket_launch_duration(), player_anim_duration(&g->player, ANIM_ROCKET_LAUNCH));
    if (g->launch_time >= duration && g->transition == TRANSITION_NONE) {
        g->launch_done = true;
        begin_world_transition(g, g->launch_target);
    }
}

static void open_editor(Game *g);

static void update_map(Game *g, bool back, bool confirm)
{
    if (g->launching) {
        update_rocket_launch(g);
        return;
    }
    if (IsKeyPressed(KEY_F2) && g->transition == TRANSITION_NONE) {
        open_editor(g);
        return;
    }
    update_world(g);
    g->entrance = entrance_under(&g->player, &g->level);
    Direction toward = DIR_NORTH;
    g->portal = portal_near(g, &toward);
    bool on_spot = g->entrance >= 0 || g->portal != 0;
    bool cooled_down = GetTime() - g->entrance_sound_time >= ENTRANCE_SOUND_COOLDOWN;
    if (on_spot && !g->was_on_spot && cooled_down) {
        sfx_play(SFX_UI_ENTRANCE);
        g->entrance_sound_time = GetTime();
    }
    g->was_on_spot = on_spot;
    bool next_open = g->world + 1 < g->world_count && game_world_done(g);
    if (back) {
        game_menu_open_pause(g);
    } else if (!confirm) {
        return;
    } else if (g->entrance >= 0 && ui_level_unlocked(game_completed(g), g->entrance)) {
        begin_transition(g, STATE_PLAYING, g->entrance);
    } else if (g->portal > 0 && next_open) {
        start_rocket_launch(g, g->level.portal_next, toward, g->world + 1);
    } else if (g->portal < 0) {
        start_rocket_launch(g, g->level.portal_prev, toward, g->world - 1);
    } else if (g->entrance >= 0 || g->portal > 0) {
        sfx_play(SFX_UI_LOCKED);
    }
}

static void open_editor(Game *g)
{
    char path[WORLD_PATH_MAX];
    int level = g->state == STATE_MAP ? WORLD_MAP : g->level_index;

    world_level_path(&g->worlds[g->world], level, path, sizeof(path));
    if (editor_open(&g->editor, path)) {
        g->editor_return = g->state == STATE_MAP ? STATE_MAP : STATE_PLAYING;
        g->state = STATE_EDITOR;
    }
}

static void update_editor(Game *g)
{
    orbit_camera_update(&g->orbit);
    float t = 1.0f - expf(-CAMERA_FOLLOW_SPEED * GetFrameTime());
    g->orbit.target = Vector3Lerp(g->orbit.target, editor_cursor_position(&g->editor), t);
    if (!editor_update(&g->editor, &g->level, orbit_camera_snapped_yaw(&g->orbit))) {
        return;
    }
    player_place(&g->player, g->level.start_x, g->level.start_y, g->level.start_z);
    init_switches(g);
    g->level_collected = 0u;
    g->lives = LIVES_START;
    if (g->editor_return == STATE_MAP) {
        place_rockets(g);
    }
    g->state = g->editor_return;
}

static void update_level(Game *g, bool back, bool confirm)
{
    if (g->state == STATE_PLAYING && IsKeyPressed(KEY_F2)) {
        open_editor(g);
        return;
    }
    if (g->hitstop > 0.0f) {
        g->hitstop -= GetFrameTime();
    } else {
        update_world(g);
    }
    if (g->state == STATE_WON && !g->progress.completed[g->world][g->level_index]) {
        progress_complete_level(&g->progress, g->world, g->level_index);
        progress_save(&g->progress);
        if (game_world_done(g) && g->world + 1 < g->world_count) {
            sfx_play(SFX_UI_UNLOCK);
        }
    }
    if (g->state == STATE_WON) {
        game_menu_update(g, back, confirm);
    } else if (back) {
        game_menu_open_pause(g);
    } else if (IsKeyPressed(settings_key(ACTION_RESTART))) {
        restart_level(g);
    }
}

void restart_level(Game *g)
{
    if (start_world_level(g, g->level_index)) {
        g->camera_intro = 0.0f; /* no intro replay on restart */
        apply_camera_view(g);
        g->state = STATE_PLAYING;
        sfx_play(SFX_UI_RESTART);
    }
}

bool game_rocket_next(const Game *g)
{
    return g->level.has_portal_next && g->world + 1 < g->world_count && game_world_done(g);
}

bool game_rocket_prev(const Game *g)
{
    return g->level.has_portal_prev && g->world > 0;
}

float game_world_hue(const Game *g)
{
    static const float WORLD_HUES[] = { 115.0f, 190.0f, 20.0f, 280.0f, 48.0f, 165.0f };
    int count = (int)(sizeof(WORLD_HUES) / sizeof(WORLD_HUES[0]));

    return WORLD_HUES[g->world % count];
}

bool game_collectible_taken(const Game *g, int index)
{
    return (g->level_collected >> index) & 1u;
}

void game_lose_life(Game *g)
{
    g->lives--;
    if (g->lives <= 0) {
        restart_level(g);
    }
}

bool game_in_title_scene(const Game *g)
{
    bool title_settings = g->state == STATE_SETTINGS && g->settings_return == STATE_TITLE;

    return g->state == STATE_TITLE || g->state == STATE_CONFIRM_NEW || title_settings;
}

GameState game_scene_state(const Game *g)
{
    if (g->state == STATE_PAUSED || (g->state == STATE_SETTINGS && g->settings_return == STATE_PAUSED)) {
        return g->paused_from;
    }
    if (g->state == STATE_EDITOR) {
        return g->editor_return;
    }
    return g->state;
}

static void play_music_while(Music music, bool active, float volume)
{
    if (!IsMusicValid(music)) {
        return;
    }
    if (active && !IsMusicStreamPlaying(music)) {
        PlayMusicStream(music);
    } else if (!active && IsMusicStreamPlaying(music)) {
        StopMusicStream(music);
    }
    SetMusicVolume(music, volume);
    UpdateMusicStream(music);
}

static float seed_shimmer(const Game *g)
{
    if (g->state != STATE_PLAYING) {
        return 0.0f;
    }
    for (int y = 0; y < g->level.height; y++) {
        for (int x = 0; x < g->level.width; x++) {
            for (int z = 0; z < g->level.depth; z++) {
                if (g->level.cells[y][x][z].type != BLOCK_STAR) {
                    continue;
                }
                float distance = Vector3Distance(g->player.position, (Vector3){ (float)x, (float)y, (float)z });
                return fmaxf(0.0f, 1.0f - distance / SEED_HEARING_DISTANCE) * SEED_SHIMMER_VOLUME;
            }
        }
    }
    return 0.0f;
}

static void play_birds(Game *g, bool in_world)
{
    if (!in_world) {
        return;
    }
    g->bird_timer -= GetFrameTime();
    if (g->bird_timer <= 0.0f) {
        sfx_play(SFX_BIRD);
        g->bird_timer = (float)GetRandomValue(BIRD_DELAY_MIN, BIRD_DELAY_MAX);
    }
}

static void update_music(Game *g)
{
    float fade = 1.0f - game_fade(g);
    float volume = fade * settings_volume(VOLUME_MUSIC);
    float ambience = fade * settings_volume(VOLUME_SFX) * WIND_VOLUME;
    bool in_menu = game_in_title_scene(g);
    bool in_world = !in_menu && g->state == game_scene_state(g);

    play_music_while(g->menu_music, in_menu, volume);
    play_music_while(g->world_music, !in_menu, volume);
    play_music_while(g->wind, !in_menu, ambience);
    sfx_loop(SFX_LOOP_CRATE, in_world && player_pushing(&g->player) ? 1.0f : 0.0f);
    sfx_loop(SFX_LOOP_PLATFORM, in_world && g->crank.active ? 1.0f : 0.0f);
    sfx_loop(SFX_LOOP_ICE_SLIDE, in_world && g->player.moving && g->player.path.slide ? 1.0f : 0.0f);
    sfx_loop(SFX_LOOP_SEED, in_world ? seed_shimmer(g) : 0.0f);
    play_birds(g, in_world);
}

void game_apply_menu_anchor(const Game *g)
{
    bool title_menu = g->state == STATE_TITLE || g->state == STATE_CONFIRM_NEW;

    ui_set_menu_anchor(title_menu ? TITLE_MENU_ANCHOR : MENU_ANCHOR_CENTER);
    ui_set_menu_color(ColorFromHSV(game_world_hue(g), MENU_PILL_SATURATION, MENU_PILL_VALUE));
}

void game_update(Game *g)
{
    game_apply_menu_anchor(g);
    bool back = IsKeyPressed(KEY_ESCAPE);
    bool confirm = ui_confirm_pressed();

    g->entrance = -1;
    g->portal = 0;
    if (g->transition != TRANSITION_NONE) {
        update_transition(g);
        back = false;
        confirm = false;
    }
    if (game_in_title_scene(g)) {
        sway_title_camera(g);
        player_update(&g->title_player, &g->title_scene, g->title_orbit.yaw, false);
    }
    switch (g->state) {
    case STATE_TITLE:
    case STATE_CONFIRM_NEW:
    case STATE_PAUSED:
        game_menu_update(g, back, confirm);
        break;
    case STATE_SETTINGS:
        if (settings_menu_update(&g->settings_selected, &g->settings_waiting)) {
            g->state = g->settings_return;
        }
        break;
    case STATE_MAP:
        update_map(g, back, confirm);
        break;
    case STATE_PLAYING:
    case STATE_WON:
        update_level(g, back, confirm);
        break;
    case STATE_EDITOR:
        update_editor(g);
        break;
    }
    block_render_update();
    vegetation_update();
    update_music(g);
}

void game_unload(Game *g)
{
    player_unload(&g->player);
    player_unload(&g->title_player);
    unload_music(&g->menu_music);
    unload_music(&g->world_music);
    unload_music(&g->wind);
    unload_assets();
}

bool game_start_map(Game *g, int world)
{
    if (world < 0 || world >= g->world_count || !load_world(g, world)) {
        return false;
    }
    ui_title_card_start(world_name(&g->worlds[g->world]), 0);
    g->state = STATE_MAP;
    return true;
}

bool game_start_file(Game *g, const char *path)
{
    if (g->world_count < 1 || !load_world(g, 0) || !start_world_path(g, path, false)) {
        return false;
    }
    g->level_index = 0;
    ui_title_card_start(world_name(&g->worlds[g->world]), 1);
    g->state = STATE_PLAYING;
    return true;
}

bool game_start_level(Game *g, int world, int level)
{
    if (world < 0 || world >= g->world_count || !load_world(g, world) || level < 0 || level >= g->level_count) {
        return false;
    }
    if (!start_world_level(g, level)) {
        return false;
    }
    g->level_index = level;
    show_level_card(g, level);
    g->state = STATE_PLAYING;
    return true;
}
