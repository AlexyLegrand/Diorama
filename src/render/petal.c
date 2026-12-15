#include <math.h>
#include "render/petal.h"
#include "render/lighting.h"

#define PETAL_MODEL_PATH "assets/collectibles/golden_petal.glb"

static const float FLOAT_HEIGHT = 0.35f;     /* above the floor */
static const float HALF_CELL = 0.5f;
static const float SPIN_PERIOD = 2.0f;
static const float BOB_HEIGHT = 0.04f;
static const float BOB_RATE = 3.0f;
static const float POP_TIME = 0.25f;
static const float POP_GROW = 1.3f;
static const float POP_SPIN = 4.0f;          /* extra turns per second of pop */
static const float FALLBACK_RADIUS = 0.1f;
static const Color GOLD_PETAL = { 242, 193, 78, 255 };

static Model model;
static bool has_model;

void petal_load(void)
{
    if (!FileExists(PETAL_MODEL_PATH)) {
        return;
    }
    model = LoadModel(PETAL_MODEL_PATH);
    has_model = IsModelValid(model);
    if (has_model) {
        lighting_apply(&model);
    }
}

void petal_unload(void)
{
    if (has_model) {
        UnloadModel(model);
        has_model = false;
    }
}

float petal_pop_duration(void)
{
    return POP_TIME;
}

void petal_draw(Vector3 cell, float spin_time, float pop_age)
{
    float scale = 1.0f;
    float angle = spin_time / SPIN_PERIOD * 360.0f;

    if (pop_age >= 0.0f) {
        if (pop_age >= POP_TIME) {
            return;
        }
        float t = pop_age / POP_TIME;
        scale = t < 0.4f ? 1.0f + (POP_GROW - 1.0f) * t / 0.4f : POP_GROW * (1.0f - (t - 0.4f) / 0.6f);
        angle += pop_age * POP_SPIN * 360.0f;
    }
    Vector3 base = { cell.x, cell.y - HALF_CELL + FLOAT_HEIGHT + sinf(spin_time * BOB_RATE) * BOB_HEIGHT, cell.z };

    if (has_model) {
        DrawModelEx(model, base, (Vector3){ 0.0f, 1.0f, 0.0f }, angle, (Vector3){ scale, scale, scale }, WHITE);
    } else {
        DrawCylinder(base, FALLBACK_RADIUS * scale, FALLBACK_RADIUS * scale, 0.04f * scale, 12, GOLD_PETAL);
    }
}
