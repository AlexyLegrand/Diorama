#include <math.h>
#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "rlgl.h"
#include "render/backdrop.h"
#include "core/asset_path.h"
#include "render/lighting.h"

static const struct {
    const char *name;
    const char *path;
    bool lit;
} SKY_ASSETS[SKY_KIND_COUNT] = {
    [SKY_CLOUD_SMALL]     = { "cloud_small",     "assets/sky/cloud_small.glb",     true },
    [SKY_CLOUD_MEDIUM]    = { "cloud_medium",    "assets/sky/cloud_medium.glb",    true },
    [SKY_CLOUD_BIG]       = { "cloud_big",       "assets/sky/cloud_big.glb",       true },
    [SKY_CLOUD_SEA]       = { "cloud_sea",       "assets/sky/cloud_sea.glb",       true },
    [SKY_FLOATING_ISLAND] = { "floating_island", "assets/sky/floating_island.glb", true },
    [SKY_RAINBOW]         = { "rainbow",         "assets/sky/rainbow.glb",         false },
    [SKY_SUN]             = { "sun",             "assets/sky/sun.glb",             false },
    [SKY_BIRD]            = { "bird",            "assets/sky/bird.glb",            true },
};
static const char *DOME_PATH = "assets/sky/sky_dome.glb";

static const float ANIM_FPS = 60.0f;
static const float BOB_SPEED = 0.35f;
static const float BOB_HEIGHT = 0.25f;
static const float BIRD_CIRCLE_RADIUS = 3.0f;
static const float BIRD_CIRCLE_SPEED = 0.4f;
#define SKY_LINE_MAX 128
#define SKY_SNOWFALL_MAX 200

static Model models[SKY_KIND_COUNT];
static Model dome;
static ModelAnimation *bird_anims;
static int bird_anim_count;

void backdrop_assets_load(const char *world_dir)
{
    for (int i = 0; i < SKY_KIND_COUNT; i++) {
        models[i] = LoadModel(asset_for_world(world_dir, SKY_ASSETS[i].path));
        if (SKY_ASSETS[i].lit) {
            lighting_apply(&models[i]);
        }
    }
    dome = LoadModel(DOME_PATH);
    bird_anims = LoadModelAnimations(asset_for_world(world_dir, SKY_ASSETS[SKY_BIRD].path), &bird_anim_count);
}

void backdrop_assets_unload(void)
{
    UnloadModelAnimations(bird_anims, bird_anim_count);
    UnloadModel(dome);
    for (int i = 0; i < SKY_KIND_COUNT; i++) {
        UnloadModel(models[i]);
    }
}

static int kind_from_name(const char *name)
{
    for (int i = 0; i < SKY_KIND_COUNT; i++) {
        if (strcmp(SKY_ASSETS[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* Settings lines: "strata r g b r g b r g b" (top, middle, base, 0..1), "sky r g b r g b r g b" (gradient top, middle, horizon, 0..1), "snowfall N", "fog r g b", "sun r g b" (a sky element named sun has 6 numbers, so 3 means color). */
static bool parse_setting(const char *line, Backdrop *backdrop)
{
    char name[32];
    Vector3 c;
    int n = 0;

    if (sscanf(line, "%31s %n", name, &n) < 1) {
        return false;
    }
    if (strcmp(name, "snowfall") == 0) {
        int count;
        if (sscanf(line + n, "%d", &count) != 1) {
            return false;
        }
        backdrop->snowfall = count < 0 ? 0 : (count > SKY_SNOWFALL_MAX ? SKY_SNOWFALL_MAX : count);
        return true;
    }
    bool is_strata = strcmp(name, "strata") == 0;
    if (is_strata || strcmp(name, "sky") == 0) {
        float v[9];
        if (sscanf(line + n, "%f %f %f %f %f %f %f %f %f", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8]) != 9) {
            return false;
        }
        Vector3 *dst = is_strata ? backdrop->strata : backdrop->sky;
        for (int i = 0; i < 3; i++) {
            dst[i] = (Vector3){ v[i * 3], v[i * 3 + 1], v[i * 3 + 2] };
        }
        (is_strata ? &backdrop->has_strata : &backdrop->has_sky)[0] = true;
        return true;
    }
    bool is_fog = strcmp(name, "fog") == 0;
    bool is_sun = strcmp(name, "sun") == 0;
    float extra;
    if (!is_fog && !is_sun) {
        return false;
    }
    if (sscanf(line + n, "%f %f %f %f", &c.x, &c.y, &c.z, &extra) != 3) {
        return false;
    }
    if (is_fog) {
        backdrop->fog = c;
    } else {
        backdrop->sun = c;
    }
    return true;
}

typedef enum { LINE_ELEMENT, LINE_SETTING, LINE_IGNORED, LINE_INVALID } LineResult;

static LineResult parse_line(const char *line, Backdrop *backdrop, SkyElement *element)
{
    char name[32];
    SkyElement e;

    if (sscanf(line, "%31s", name) != 1) {
        return LINE_IGNORED;
    }
    if (parse_setting(line, backdrop)) {
        return LINE_SETTING;
    }
    int kind = kind_from_name(name);
    if (kind < 0) {
        return LINE_IGNORED;
    }
    if (sscanf(line, "%31s %f %f %f %f %f", name, &e.offset.x, &e.offset.y, &e.offset.z, &e.scale, &e.yaw) != 6
        || e.scale <= 0.0f) {
        return LINE_INVALID;
    }
    e.kind = (SkyKind)kind;
    if (e.kind == SKY_SUN) {
        /* Same world frame as the shadows: the visible sun sits where the light comes from. */
        e.offset = Vector3Scale(lighting_sun_direction(), Vector3Length(e.offset));
    }
    *element = e;
    return LINE_ELEMENT;
}

bool backdrop_load(Backdrop *backdrop, const char *path)
{
    backdrop->count = 0;
    backdrop->snowfall = 0;
    backdrop->has_strata = false;
    backdrop->has_sky = false;
    backdrop->fog = lighting_default_fog();
    backdrop->sun = lighting_default_sun();
    if (!FileExists(path)) {
        return true;
    }
    char *text = LoadFileText(path);
    if (text == NULL) {
        return false;
    }
    bool ok = true;
    int line_number = 0;
    for (char *line = strtok(text, "\n"); line != NULL && ok; line = strtok(NULL, "\n")) {
        line_number++;
        char trimmed[SKY_LINE_MAX];
        if (sscanf(line, " %127[^\r]", trimmed) != 1 || trimmed[0] == '#') {
            continue;
        }
        if (backdrop->count >= BACKDROP_MAX_ELEMENTS) {
            TraceLog(LOG_WARNING, "BACKDROP: [%s] line %d is over the limit", path, line_number);
            ok = false;
            break;
        }
        LineResult result = parse_line(trimmed, backdrop, &backdrop->elements[backdrop->count]);
        if (result == LINE_ELEMENT) {
            backdrop->count++;
        } else if (result != LINE_SETTING) {
            TraceLog(LOG_WARNING, "BACKDROP: [%s] line %d is %s", path, line_number,
                     result == LINE_INVALID ? "invalid" : "ignored (unknown)");
            ok = result != LINE_INVALID;
        }
    }
    UnloadFileText(text);
    return ok;
}

void backdrop_draw_dome(Vector3 center)
{
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    DrawModel(dome, center, 1.0f, WHITE);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

static void draw_model(SkyKind kind, Vector3 position, float yaw, float scale)
{
    DrawModelEx(models[kind], position, (Vector3){ 0.0f, 1.0f, 0.0f }, yaw, (Vector3){ scale, scale, scale }, WHITE);
}

static void draw_bird(const SkyElement *e, Vector3 anchor, float time, int index)
{
    float angle = time * BIRD_CIRCLE_SPEED + (float)index;
    Vector3 position = {
        anchor.x + cosf(angle) * BIRD_CIRCLE_RADIUS * e->scale,
        anchor.y,
        anchor.z + sinf(angle) * BIRD_CIRCLE_RADIUS * e->scale,
    };
    float heading = atan2f(-sinf(angle), cosf(angle)) * RAD2DEG;

    draw_model(SKY_BIRD, position, heading, e->scale);
}

void backdrop_draw(const Backdrop *backdrop, Vector3 center, Camera3D camera)
{
    float time = (float)GetTime();

    if (bird_anim_count > 0) {
        int frame = (int)fmodf(time * ANIM_FPS, (float)bird_anims[0].keyframeCount);
        UpdateModelAnimation(models[SKY_BIRD], bird_anims[0], frame);
    }
    for (int i = 0; i < backdrop->count; i++) {
        const SkyElement *e = &backdrop->elements[i];
        Vector3 anchor = { center.x + e->offset.x, center.y + e->offset.y, center.z + e->offset.z };

        if (e->kind == SKY_BIRD) {
            draw_bird(e, anchor, time, i);
            continue;
        }
        if (e->kind == SKY_SUN) {
            float yaw = atan2f(camera.position.x - anchor.x, camera.position.z - anchor.z) * RAD2DEG;
            draw_model(SKY_SUN, anchor, yaw, e->scale);
            continue;
        }
        if (e->kind != SKY_CLOUD_SEA) {
            anchor.y += sinf(time * BOB_SPEED + (float)i) * BOB_HEIGHT;
        }
        draw_model(e->kind, anchor, e->yaw, e->scale);
    }
}
