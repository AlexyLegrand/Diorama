#include <math.h>
#include "render/snow.h"
#include "rlgl.h"

static const float SNOW_HALF_WIDTH = 9.0f;
static const float SNOW_TOP = 12.0f;
static const float SNOW_BOTTOM = -4.0f;
static const float SNOW_FALL_MIN = 0.5f;
static const float SNOW_FALL_MAX = 1.0f;
static const float SNOW_SWAY = 0.35f;
static const float SNOW_SIZE_MIN = 0.09f;
static const float SNOW_SIZE_MAX = 0.18f;
static const unsigned char SNOW_ALPHA = 200;
static const int SNOW_TEXTURE_SIZE = 16;

typedef struct {
    Vector3 position;
    float fall_speed;
    float size;
    float phase;
} Flake;

static Flake flakes[SNOW_MAX];
static int active;
static Vector3 anchor;
static Texture2D flake_texture;

void snow_load(void)
{
    Image image = GenImageGradientRadial(SNOW_TEXTURE_SIZE, SNOW_TEXTURE_SIZE, 0.2f, WHITE, (Color){ 255, 255, 255, 0 });

    flake_texture = LoadTextureFromImage(image);
    UnloadImage(image);
}

void snow_unload(void)
{
    UnloadTexture(flake_texture);
}

static float random_unit(void)
{
    return (float)GetRandomValue(0, 10000) / 10000.0f;
}

static void reseed(int count, Vector3 center)
{
    active = count;
    anchor = center;
    for (int i = 0; i < count; i++) {
        flakes[i].position = (Vector3){
            center.x + (random_unit() * 2.0f - 1.0f) * SNOW_HALF_WIDTH,
            center.y + SNOW_BOTTOM + random_unit() * (SNOW_TOP - SNOW_BOTTOM),
            center.z + (random_unit() * 2.0f - 1.0f) * SNOW_HALF_WIDTH,
        };
        flakes[i].fall_speed = SNOW_FALL_MIN + random_unit() * (SNOW_FALL_MAX - SNOW_FALL_MIN);
        flakes[i].size = SNOW_SIZE_MIN + random_unit() * (SNOW_SIZE_MAX - SNOW_SIZE_MIN);
        flakes[i].phase = random_unit() * 6.28f;
    }
}

void snow_update(int count, Vector3 center, float dt)
{
    count = count < 0 ? 0 : (count > SNOW_MAX ? SNOW_MAX : count);
    if (count != active || center.x != anchor.x || center.y != anchor.y || center.z != anchor.z) {
        reseed(count, center);
    }
    for (int i = 0; i < active; i++) {
        Flake *f = &flakes[i];
        f->position.y -= f->fall_speed * dt;
        f->position.x += sinf((float)GetTime() * 0.8f + f->phase) * SNOW_SWAY * dt;
        if (f->position.y < anchor.y + SNOW_BOTTOM) {
            f->position.y += SNOW_TOP - SNOW_BOTTOM;
        }
    }
}

void snow_draw(Camera3D camera)
{
    if (active == 0) {
        return;
    }
    rlDisableDepthMask();
    for (int i = 0; i < active; i++) {
        DrawBillboard(camera, flake_texture, flakes[i].position, flakes[i].size, (Color){ 255, 255, 255, SNOW_ALPHA });
    }
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
}
