#include <math.h>
#include "render/burr_render.h"
#include "entities/burr.h"
#include "entities/player.h"
#include "render/lighting.h"

#define BURR_MODEL_PATH "assets/enemy/burr.glb"

static const float BOB_RATE = 9.0f;
static const float BOB_HEIGHT = 0.04f;
static const float TURN_SQUASH = 0.18f;
static const float FALLBACK_RADIUS = 0.27f;
static const float SHADOW_RADIUS = 0.3f;
static const float SHADOW_THICKNESS = 0.005f;
static const float HALF_CELL = 0.5f;
static const Color FALLBACK_COLOR = { 138, 106, 58, 255 };

static Model model;
static bool has_model;

void burr_render_load(void)
{
    if (!FileExists(BURR_MODEL_PATH)) {
        TraceLog(LOG_INFO, "BURR: %s missing, using a sphere", BURR_MODEL_PATH);
        return;
    }
    model = LoadModel(BURR_MODEL_PATH);
    has_model = IsModelValid(model);
    if (has_model) {
        lighting_apply(&model);
    }
}

void burr_render_unload(void)
{
    if (has_model) {
        UnloadModel(model);
        has_model = false;
    }
}

static void draw_one(const Burr *burr, bool shadow_pass)
{
    Vector3 p = burr_position(burr);
    float walk = burr->moving ? 1.0f : 0.0f;
    float bob = fabsf(sinf(burr->phase * BOB_RATE)) * BOB_HEIGHT * walk;
    float squash = sinf(burr->turn_spin * PI) * TURN_SQUASH;
    float angle = player_model_angle(burr->dir) + burr->turn_spin * 180.0f;
    Vector3 base = { p.x, p.y - HALF_CELL, p.z };

    if (!shadow_pass) {
        DrawCylinder((Vector3){ base.x, base.y + 0.01f, base.z }, SHADOW_RADIUS, SHADOW_RADIUS, SHADOW_THICKNESS, 16, Fade(BLACK, 0.3f));
    }
    base.y += bob;
    Vector3 scale = { 1.0f + squash * 0.5f, 1.0f - squash, 1.0f + squash * 0.5f };
    if (has_model) {
        DrawModelEx(model, base, (Vector3){ 0.0f, 1.0f, 0.0f }, angle, scale, WHITE);
    } else {
        DrawSphereEx((Vector3){ base.x, base.y + FALLBACK_RADIUS, base.z }, FALLBACK_RADIUS, 12, 12, FALLBACK_COLOR);
    }
}

void burr_render_draw(bool shadow_pass)
{
    int count;
    const Burr *list = burrs_list(&count);

    for (int i = 0; i < count; i++) {
        if (list[i].alive) {
            draw_one(&list[i], shadow_pass);
        }
    }
}
