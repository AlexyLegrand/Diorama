#include <math.h>
#include <stddef.h>
#include "render/switch_render.h"
#include "render/lighting.h"
#include "core/asset_path.h"
#include "raymath.h"
#include "rlgl.h"

#define PLATE_MODEL_PATH  "assets/switch/plate.glb"
#define TOGGLE_MODEL_PATH "assets/switch/toggle_block.glb"

static const float PLATE_SINK = 0.05f;
static const float PLATE_TIME = 0.08f;
static const float TOGGLE_TIME = 0.25f;
static const float TOGGLE_RISE_FROM = 0.6f;   /* a rising block starts this far below its cell */
static const float GHOST_ALPHA = 0.3f;
static const float GHOST_SCALE = 0.92f;
static const float HALF_CELL = 0.5f;
static const Color TEAL = { 47, 179, 168, 255 };
static const float PLATE_FALLBACK_RADIUS = 0.4f;
static const float PLATE_FALLBACK_HEIGHT = 0.08f;
static const int PLATE_FALLBACK_SLICES = 20;

static const Level *current_level;
static Model plate_model;
static Model toggle_model;
static bool has_plate;
static bool has_toggle;
static float plate_press[LEVEL_MAX_PLATES];   /* 0 up, 1 down */
static float toggle_up[LEVEL_MAX_TOGGLES];    /* 0 lowered, 1 raised */

static bool load_optional(Model *model, const char *path)
{
    if (!FileExists(path)) {
        TraceLog(LOG_INFO, "SWITCH: %s missing, using a fallback", path);
        return false;
    }
    *model = LoadModel(path);
    if (!IsModelValid(*model)) {
        return false;
    }
    lighting_apply(model);
    return true;
}

void switch_render_load(const char *world_dir)
{
    has_plate = load_optional(&plate_model, asset_for_world(world_dir, PLATE_MODEL_PATH));
    has_toggle = load_optional(&toggle_model, asset_for_world(world_dir, TOGGLE_MODEL_PATH));
}

void switch_render_unload(void)
{
    if (has_plate) {
        UnloadModel(plate_model);
        has_plate = false;
    }
    if (has_toggle) {
        UnloadModel(toggle_model);
        has_toggle = false;
    }
}

static bool cell_is_raised(const Level *level, int i)
{
    GridPos t = level->toggles[i];

    return level->cells[t.y][t.x][t.z].type == BLOCK_TOGGLE;
}

void switch_render_reset(const Level *level)
{
    for (int i = 0; i < level->plate_count; i++) {
        plate_press[i] = 0.0f;
    }
    for (int i = 0; i < level->toggle_count; i++) {
        toggle_up[i] = cell_is_raised(level, i) ? 1.0f : 0.0f;
    }
}

static float approach(float value, float target, float step)
{
    if (value < target) {
        return fminf(target, value + step);
    }
    return fmaxf(target, value - step);
}

bool switch_render_update(const Level *level, GridPos player, float dt)
{
    bool finished_rising = false;

    current_level = level;
    for (int i = 0; i < level->plate_count; i++) {
        GridPos p = level->plates[i];
        bool down = (player.x == p.x && player.y == p.y && player.z == p.z) || level->cells[p.y][p.x][p.z].type == BLOCK_CRATE;
        plate_press[i] = approach(plate_press[i], down ? 1.0f : 0.0f, dt / PLATE_TIME);
    }
    for (int i = 0; i < level->toggle_count; i++) {
        bool raised = cell_is_raised(level, i);
        float before = toggle_up[i];

        toggle_up[i] = approach(before, raised ? 1.0f : 0.0f, dt / TOGGLE_TIME);
        finished_rising = finished_rising || (raised && before < 1.0f && toggle_up[i] >= 1.0f);
    }
    return finished_rising;
}

static float ease_out(float t)
{
    return 1.0f - (1.0f - t) * (1.0f - t);
}

void switch_render_draw_plates(const Level *level)
{
    for (int i = 0; i < level->plate_count; i++) {
        GridPos p = level->plates[i];
        Vector3 base = { (float)p.x, p.y - HALF_CELL - PLATE_SINK * plate_press[i], (float)p.z };

        if (has_plate) {
            DrawModelEx(plate_model, base, (Vector3){ 0.0f, 1.0f, 0.0f }, 0.0f, (Vector3){ 1.0f, 1.0f, 1.0f }, WHITE);
        } else {
            DrawCylinder(base, PLATE_FALLBACK_RADIUS, PLATE_FALLBACK_RADIUS, PLATE_FALLBACK_HEIGHT, PLATE_FALLBACK_SLICES, TEAL);
        }
    }
}

static int toggle_index(const Level *level, int x, int y, int z)
{
    for (int i = 0; i < level->toggle_count; i++) {
        GridPos t = level->toggles[i];
        if (t.x == x && t.y == y && t.z == z) {
            return i;
        }
    }
    return -1;
}

static void draw_toggle_model(Vector3 center, float scale, Color tint)
{
    Vector3 base = { center.x, center.y - HALF_CELL, center.z };

    if (has_toggle) {
        DrawModelEx(toggle_model, base, (Vector3){ 0.0f, 1.0f, 0.0f }, 0.0f, (Vector3){ scale, scale, scale }, tint);
    } else {
        DrawCube((Vector3){ center.x, center.y, center.z }, scale, scale, scale, (Color){ TEAL.r, TEAL.g, TEAL.b, tint.a });
    }
}

void switch_render_draw_toggle(Vector3 center)
{
    int i = current_level != NULL ? toggle_index(current_level, (int)center.x, (int)center.y, (int)center.z) : -1;

    if (i >= 0 && toggle_up[i] < 1.0f) {
        return; /* moving: drawn by switch_render_draw_ghosts */
    }
    draw_toggle_model(center, 1.0f, WHITE);
}

void switch_render_draw_ghosts(const Level *level)
{
    bool any = false;

    current_level = level;
    for (int i = 0; i < level->toggle_count; i++) {
        any = any || toggle_up[i] < 1.0f;
    }
    if (!any) {
        return;
    }
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    for (int i = 0; i < level->toggle_count; i++) {
        GridPos t = level->toggles[i];
        float e = ease_out(toggle_up[i]);
        float alpha = GHOST_ALPHA + (1.0f - GHOST_ALPHA) * e;
        float scale = GHOST_SCALE + (1.0f - GHOST_SCALE) * e;
        Vector3 center = { (float)t.x, t.y - TOGGLE_RISE_FROM * (1.0f - e) * (cell_is_raised(level, i) ? 1.0f : 0.0f), (float)t.z };

        if (toggle_up[i] >= 1.0f) {
            continue;
        }
        draw_toggle_model(center, scale, Fade(WHITE, alpha));
        rlDrawRenderBatchActive();
    }
    rlEnableDepthMask();
}
