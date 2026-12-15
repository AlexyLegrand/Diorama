#include <math.h>
#include <stddef.h>
#include "raylib.h"
#include "core/script.h"
#include "raymath.h"
#include "rlgl.h"
#include "game/game.h"
#include "game/game_internal.h"
#include "core/settings.h"
#include "render/block_render.h"
#include "render/lighting.h"
#include "render/vegetation.h"
#include "render/sky.h"
#include "render/title_logo.h"
#include "render/rocket.h"
#include "render/collectible.h"
#include "render/dust.h"
#include "render/snow.h"
#include "render/postfx.h"
#include "render/shadow.h"
#include "render/dressing.h"
#include "render/island_base.h"
#include "render/switch_render.h"
#include "render/burr_render.h"
#include "render/petal.h"
#include "game/editor.h"
#include "entities/player.h"
#include "ui/ui.h"
#include "core/i18n.h"
#include "ui/settings_menu.h"

static const int FPS_MARGIN = 20;
static const int FPS_WIDTH = 100;
static const float PAUSE_SHADE = 0.5f;
static const float STAMP_DELAY = 0.35f;
static const float STAMP_DURATION = 0.3f;
static const float STAMP_SCALE_START = 1.6f;
static const float STAMP_OVERSHOOT = 2.2f;
static const int STAMP_FONT_SIZE = 110;
static const float STAMP_Y_RATIO = 0.2f;
static const Color STAMP_COLOR = { 255, 200, 60, 255 };
static const Color STAMP_SHADOW = { 90, 50, 20, 255 };
static const float TITLE_SHIFT = 0.13f;
static const float TITLE_SHIFT_SPEED = 6.0f;
static const float TITLE_BLUR = 0.0f;
static const float GAME_BLUR = 1.0f;
static const float ROCKET_FLOOR_OFFSET = 0.5f;
static const float COLLECTIBLE_PHASE = 0.7f;
static const float PETAL_RIM_BOOST = 0.25f;
static const int IRIS_SEGMENTS = 128;

static bool shadow_pass;

static void draw_blocks(const Level *level, const Player *player, const CrankAnim *crank)
{
    GridPos crate_cell;
    Vector3 crate_position;
    Cell crate;

    GridPos crank_cell;
    float bounce;

    block_render_set_crank_glow(!crank->active && player_usable_crank(player, level, &crank_cell) ? &crank_cell : NULL);
    if (player_moving_crate(player, &crate_cell, &crate_position, &crate)) {
        level_draw(level, &crate_cell, crank->active);
        draw_block_at(crate_position, crate);
    } else if (player_crate_bounce(player, &crate_cell, &bounce)) {
        Cell landed = level->cells[crate_cell.y][crate_cell.x][crate_cell.z];
        level_draw(level, &crate_cell, crank->active);
        rlPushMatrix();
        rlTranslatef((float)crate_cell.x, crate_cell.y - 0.5f, (float)crate_cell.z);
        rlScalef(1.0f + bounce * 0.5f, 1.0f - bounce, 1.0f + bounce * 0.5f);
        rlTranslatef(0.0f, 0.5f, 0.0f);
        draw_block_at((Vector3){ 0.0f, 0.0f, 0.0f }, landed);
        rlPopMatrix();
    } else {
        level_draw(level, NULL, crank->active);
    }
}

static void draw_world(const Level *level, const Player *player, const CrankAnim *crank, bool show_player)
{
    draw_blocks(level, player, crank);
    if (!shadow_pass) {
        island_base_draw(level);
        switch_render_draw_plates(level);
        dressing_draw(level);
    }
    vegetation_draw(level);
    if (crank->active) {
        crank_draw_platform(crank);
    }
    if (show_player) {
        if (!shadow_pass) {
            player_draw_silhouette(player);
        }
        player_draw(player);
    }
}

static void draw_collectibles(const Game *g)
{
    double now = GetTime();

    for (int i = 0; i < g->level.collectible_count; i++) {
        GridPos cell = g->level.collectibles[i];
        Vector3 position = { (float)cell.x, (float)cell.y, (float)cell.z };
        if (game_collectible_taken(g, i)) {
            float elapsed = (float)(now - g->collect_times[i]);
            if (elapsed < collectible_collect_duration()) {
                collectible_draw(position, 0.0f, elapsed, false);
            }
            continue;
        }
        bool owned = progress_has_collectible(&g->progress, g->world, g->level_index, i);
        collectible_draw(position, (float)now + i * COLLECTIBLE_PHASE, -1.0f, owned);
    }
}

static void draw_petals(const Game *g)
{
    double now = GetTime();

    if (g->level.petal_count == 0) {
        return;
    }
    lighting_set_rim_boost(PETAL_RIM_BOOST);
    for (int i = 0; i < g->level.petal_count; i++) {
        GridPos c = g->level.petals[i];
        bool taken = (g->petals_taken >> i) & 1u;
        petal_draw((Vector3){ (float)c.x, (float)c.y, (float)c.z }, (float)now + i * COLLECTIBLE_PHASE,
                   taken ? (float)(now - g->petal_times[i]) : -1.0f);
    }
    lighting_set_rim_boost(0.0f);
}

static void draw_rocket(const Game *g, GridPos pad)
{
    bool launching = g->launching && g->launch_pad.x == pad.x && g->launch_pad.y == pad.y
                     && g->launch_pad.z == pad.z;
    Vector3 base = { (float)pad.x, pad.y - ROCKET_FLOOR_OFFSET, (float)pad.z };

    if (launching && g->launch_done) {
        return;
    }
    rocket_draw(base, launching ? player_model_angle(g->launch_dir) : 0.0f,
                launching ? g->launch_time : 0.0f);
}

static void draw_objects(Game *g, bool in_menu)
{
    Vector3 scene_center = level_center(in_menu ? &g->title_scene : &g->level);

    if (in_menu) {
        level_draw(&g->title_scene, NULL, false);
        if (!shadow_pass) {
            dressing_draw(&g->title_scene);
        }
        vegetation_draw(&g->title_scene);
        player_draw(&g->title_player);
        if (g->state != STATE_SETTINGS) {
            title_logo_draw(scene_center);
        }
        return;
    }
    draw_world(&g->level, &g->player, &g->crank, !g->launch_done);
    burr_render_draw(shadow_pass);
    draw_collectibles(g);
    draw_petals(g);
    if (game_scene_state(g) == STATE_MAP) {
        ui_draw_entrances(&g->level, game_completed(g));
        if (game_rocket_next(g)) {
            draw_rocket(g, g->level.portal_next);
        } else if (g->level.has_portal_next) {
            ui_draw_portal(g->level.portal_next, false);
        }
        if (game_rocket_prev(g)) {
            draw_rocket(g, g->level.portal_prev);
        }
    }
}

static void draw_shadows(Game *g, bool in_menu)
{
    const Level *level = in_menu ? &g->title_scene : &g->level;
    Vector3 size = { (float)level->width, (float)level->height, (float)level->depth };

    shadow_begin(level_center(level), Vector3Length(size) / 2.0f);
    shadow_pass = true;
    draw_objects(g, in_menu);
    shadow_pass = false;
    shadow_end();
    shadow_apply();
}

static const Backdrop *scene_sky(Game *g, bool in_menu)
{
    return in_menu ? &g->title_sky
                   : (game_scene_state(g) == STATE_MAP ? &g->map_sky : &g->level_skies[g->level_index]);
}

static void draw_scene(Game *g, bool in_menu, Camera3D camera)
{
    const Backdrop *sky = scene_sky(g, in_menu);
    Vector3 scene_center = in_menu ? level_center(&g->title_scene) : level_center(&g->level);

    lighting_set_palette(sky->fog, sky->sun);
    lighting_set_strata(sky->has_strata ? sky->strata : lighting_default_strata(sky->snowfall > 0), sky->has_strata);
    snow_update(sky->snowfall, scene_center, GetFrameTime());
    backdrop_draw(sky, scene_center, camera);
    if (!in_menu) {
        /* Depth prepass of the blocks: the heavy block shader then runs only on visible pixels. */
        lighting_set_depth_only(true);
        draw_blocks(&g->level, &g->player, &g->crank);
        rlDrawRenderBatchActive();
        lighting_set_depth_only(false);
    }
    draw_objects(g, in_menu);
    if (!in_menu) {
        switch_render_draw_ghosts(&g->level);
        block_render_draw_beam(camera.position, g->player.position);
        dust_draw();
        snow_draw(camera);
    }
    if (g->state == STATE_EDITOR) {
        editor_draw_cursor(&g->editor);
    }
}

static const char *portal_prompt(const Game *g)
{
    if (g->launching) {
        return NULL;
    }
    if (g->portal < 0 && g->world > 0) {
        return TextFormat(tr(TXT_PORTAL_BACK), world_name(&g->worlds[g->world - 1]));
    }
    if (g->portal <= 0) {
        return NULL;
    }
    if (g->world + 1 >= g->world_count) {
        return tr(TXT_PORTAL_SOON);
    }
    if (!game_world_done(g)) {
        return tr(TXT_PORTAL_LOCKED);
    }
    return TextFormat(tr(TXT_PORTAL_NEXT), world_name(&g->worlds[g->world + 1]));
}

/* "Clear!" stamp: lands from 1.6x to 1.0x with an overshoot (ease out back), then stays. */
static void draw_clear_stamp(const Game *g)
{
    float age = (float)(GetTime() - g->win_time) - STAMP_DELAY;

    if (g->state != STATE_WON || age < 0.0f) {
        return;
    }
    float t = fminf(age / STAMP_DURATION, 1.0f);
    float back = 1.0f + (STAMP_OVERSHOOT + 1.0f) * powf(t - 1.0f, 3.0f) + STAMP_OVERSHOOT * powf(t - 1.0f, 2.0f);
    float scale = STAMP_SCALE_START + (1.0f - STAMP_SCALE_START) * back;
    int size = (int)((float)ui_px(STAMP_FONT_SIZE) * scale);
    const char *text = tr(TXT_CLEAR_STAMP);
    int x = (GetScreenWidth() - ui_measure(text, size)) / 2;
    int y = (int)((float)GetScreenHeight() * STAMP_Y_RATIO) - size / 2;
    int shadow = size / 20 + 2;

    ui_text(text, x + shadow, y + shadow, size, Fade(STAMP_SHADOW, t));
    ui_text(text, x, y, size, Fade(STAMP_COLOR, t));
}

static void track_menu_changes(const Game *g)
{
    static GameState last_state = STATE_TITLE;

    if (g->state != last_state) {
        ui_menu_restart_animation();
        last_state = g->state;
    }
}

/* Pause: the level title and the lotus collected so far, drawn over the dimmed scene. */
static void draw_pause_summary(const Game *g)
{
    bool owned[LEVEL_MAX_COLLECTIBLES];
    float no_pop[LEVEL_MAX_COLLECTIBLES];

    for (int i = 0; i < g->level.collectible_count; i++) {
        owned[i] = progress_has_collectible(&g->progress, g->world, g->level_index, i) || game_collectible_taken(g, i);
        no_pop[i] = -1.0f;
    }
    ui_draw_level_card(TextFormat(tr(TXT_HUD_TITLE), world_name(&g->worlds[g->world]), g->level_index + 1), 1.0f);
    ui_draw_collectible_slots(g->level.collectible_count, owned, no_pop);
    int row = 1;
    if (g->level.petal_count > 0) {
        ui_draw_summary_line(TextFormat(tr(TXT_PAUSE_PETALS), g->petals_run, g->level.petal_count), row++);
    }
    Challenge goal = g->challenges[g->level_index];
    if (goal.type != CHALLENGE_NONE && g->progress.completed[g->world][g->level_index]) {
        ui_draw_summary_line(TextFormat(tr(TXT_CHALLENGE_LABEL), challenge_text(goal)), row++);
        if (g->progress.challenge[g->world][g->level_index]) {
            ui_draw_summary_line(tr(TXT_CHALLENGE_DONE), row);
        }
    }
}

static void draw_overlay(const Game *g, Camera3D camera)
{
    if (g->state == STATE_EDITOR) {
        editor_draw_hud(&g->editor);
        return;
    }
    GameState scene = game_scene_state(g);
    bool in_title = game_in_title_scene(g);
    bool show_hints = g->state != STATE_SETTINGS && !game_menu_active(g);

    if (!in_title && scene == STATE_MAP) {
        ui_draw_map_hud(camera, &g->level, game_completed(g), g->entrance,
                        portal_prompt(g), show_hints);
        ui_set_map_medals(g->progress.challenge[g->world]);
        ui_draw_map_counters(g->progress.seeds, g->progress.collectibles, g->progress.petals);
    } else if (!in_title) {
        bool owned[LEVEL_MAX_COLLECTIBLES];
        float pop_ages[LEVEL_MAX_COLLECTIBLES];
        for (int i = 0; i < g->level.collectible_count; i++) {
            owned[i] = progress_has_collectible(&g->progress, g->world, g->level_index, i);
            pop_ages[i] = game_collectible_taken(g, i) ? (float)(GetTime() - g->collect_times[i]) : -1.0f;
        }
        hud_draw(show_hints);
        ui_draw_lives(g->lives);
        ui_draw_collectible_slots(g->level.collectible_count, owned, pop_ages);
        if (g->level.petal_count > 0) {
            ui_draw_petals(g->petals_run, (float)(GetTime() - g->petal_hud_at));
        }
        draw_clear_stamp(g);
        Challenge goal = g->challenges[g->level_index];
        if (g->state == STATE_WON && g->challenge_result != 0) {
            const char *text = challenge_text(goal);
            ui_draw_challenge_plate(g->challenge_result == 2 && g->first_clear ? TextFormat(tr(TXT_CHALLENGE_NEW), text) : TextFormat(tr(TXT_CHALLENGE_LABEL), text),
                                    g->challenge_result, (float)(GetTime() - g->win_time));
        }
    }
    if (!in_title) {
        ui_title_card_draw();
    }
    if (!in_title && scene != g->state) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, PAUSE_SHADE));
        if (g->state == STATE_PAUSED && g->paused_from == STATE_PLAYING) {
            draw_pause_summary(g);
        }
    }
    if (g->state == STATE_SETTINGS) {
        settings_menu_draw(g->settings_selected, g->settings_waiting);
    } else if (game_menu_active(g)) {
        game_menu_draw(g);
    }
    if (settings_show_fps()) {
        DrawFPS(GetScreenWidth() - FPS_WIDTH, FPS_MARGIN);
    }
}

/* Iris: a black ring whose hole closes on Sprout (screen center in the title scene). */
static void draw_transition(const Game *g, Camera3D camera)
{
    float fade = game_fade(g);
    int w = GetScreenWidth();
    int h = GetScreenHeight();

    if (fade <= 0.0f) {
        return;
    }
    if (fade >= 1.0f) {
        DrawRectangle(0, 0, w, h, BLACK);
        return;
    }
    Vector2 center = { w / 2.0f, h / 2.0f };
    if (!game_in_title_scene(g)) {
        center = GetWorldToScreen(g->player.position, camera);
    }
    float far_x = fmaxf(center.x, w - center.x);
    float far_y = fmaxf(center.y, h - center.y);
    float outer = sqrtf(far_x * far_x + far_y * far_y) + 2.0f;
    DrawRing(center, outer * (1.0f - fade), outer, 0.0f, 360.0f, IRIS_SEGMENTS, BLACK);
}

/* The title menu is a column on the left third, so the island and logo slide to the right. */
static void shift_title_scene(Camera3D *camera, bool menu_on_left)
{
    static float shift;
    float forward_x = camera->target.x - camera->position.x;
    float forward_z = camera->target.z - camera->position.z;
    float length = sqrtf(forward_x * forward_x + forward_z * forward_z);
    float aspect = (float)GetScreenWidth() / (float)GetScreenHeight();
    float view_width = 2.0f * Vector3Distance(camera->position, camera->target) * tanf(camera->fovy * DEG2RAD / 2.0f) * aspect;

    shift += ((menu_on_left ? TITLE_SHIFT : 0.0f) - shift) * fminf(1.0f, TITLE_SHIFT_SPEED * GetFrameTime());
    if (length <= 0.0f) {
        return;
    }
    /* camera right = forward x up, flattened; moving the camera left slides the scene right */
    float move = shift * view_width;
    camera->position.x -= (-forward_z / length) * move;
    camera->position.z -= (forward_x / length) * move;
    camera->target.x -= (-forward_z / length) * move;
    camera->target.z -= (forward_x / length) * move;
}

void game_draw(Game *g)
{
    bool in_menu = game_in_title_scene(g);
    Camera3D camera = orbit_camera_to_raylib(in_menu ? &g->title_orbit : &g->orbit);

    shift_title_scene(&camera, in_menu && (g->state == STATE_TITLE || g->state == STATE_CONFIRM_NEW));

    lighting_update(camera.position);
    lighting_set_level(in_menu ? &g->title_scene : &g->level);
    BeginDrawing();
    draw_shadows(g, in_menu);
    postfx_set_blur(in_menu ? TITLE_BLUR : GAME_BLUR);
    postfx_begin();
    const Backdrop *bg = scene_sky(g, in_menu);
    sky_draw_background(bg->has_sky ? bg->sky : NULL);
    BeginMode3D(camera);
    draw_scene(g, in_menu, camera);
    EndMode3D();
    sky_draw_vignette();
    postfx_end();
    game_apply_menu_anchor(g);
    track_menu_changes(g);
    draw_overlay(g, camera);
    draw_transition(g, camera);
    script_capture();
    EndDrawing();
}

