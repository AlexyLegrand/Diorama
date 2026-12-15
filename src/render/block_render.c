#include "render/block_render.h"
#include "render/lighting.h"
#include "render/switch_render.h"
#include "core/asset_path.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <string.h>
#include <stddef.h>

#define MODEL_FACING_OFFSET 90.0f
#define REWARD_MODEL_PATH   "assets/reward/golden_seed.glb"
#define PEDESTAL_MODEL_PATH "assets/reward/seed_pedestal.glb"
#define PEDESTAL_LIFT       0.07f
#define SEED_SCALE          1.6f
#define BEAM_HEIGHT         7.0f
#define BEAM_HALF_WIDTH     0.32f
#define BEAM_ALPHA          0.6f
#define BEAM_FADE_NEAR      1.0f
#define BEAM_FADE_FAR       2.5f
#define CRANK_MODEL_PATH    "assets/crank/crank.glb"
#define CRANK_SCALE         0.7f
#define ANIM_FPS            60.0f
#define CRANK_GLOW_BASE     0.3f
#define CRANK_GLOW_PULSE    0.2f
#define CRANK_GLOW_SPEED    3.0f
#define ICE_FALLBACK_TINT   ((Color){ 200, 235, 255, 255 })

static Model block_models[BLOCK_COUNT];
#define MATERIAL_COUNT 4
static const char *MATERIAL_PATHS[MATERIAL_COUNT] = {
    NULL, "assets/blocks/block_stone.glb", "assets/blocks/block_wood.glb", "assets/blocks/block_brick.glb",
};
static Model material_models[MATERIAL_COUNT]; /* index 0 unused: the default block */
static bool material_loaded[MATERIAL_COUNT];
static Model seed_pedestal;
static Vector3 star_center;
static bool star_drawn;
static bool ice_is_fallback;
static bool platform_is_fallback;
static bool crank_glowing;
static GridPos crank_glow_cell;
static ModelAnimation *reward_anims;
static int reward_anim_count;
static int reward_idle_index = -1;
static int reward_collect_index = -1;
static float reward_frame;
static bool reward_collecting;
static bool reward_collect_done;
static ModelAnimation *crank_anims;
static int crank_anim_count;

static const char *BLOCK_MODEL_PATHS[BLOCK_COUNT] = {
    [BLOCK_GROUND] = "assets/blocks/block.glb",
    [BLOCK_CRATE]  = "assets/push/crate_big.glb",
    [BLOCK_STAIRS] = "assets/blocks/stairs.glb",
    [BLOCK_ICE]    = "assets/blocks/ice.glb",
    [BLOCK_PLATFORM] = "assets/blocks/platform.glb",
    [BLOCK_LADDER] = "assets/blocks/ladder.glb",
    [BLOCK_STAR]   = REWARD_MODEL_PATH,
    [BLOCK_CRANK]  = CRANK_MODEL_PATH,
};

static float direction_to_rotation_angle(Direction dir)
{
    static const float angles[] = {
        [DIR_EAST]  = 0.0f,
        [DIR_NORTH] = 90.0f,
        [DIR_WEST]  = 180.0f,
        [DIR_SOUTH] = 270.0f,
    };

    return angles[dir];
}

static int find_bone(Model model, const char *name)
{
    for (int i = 0; i < model.skeleton.boneCount; i++) {
        if (strcmp(model.skeleton.bones[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static void rebuild_wheel_spin(void)
{
    int wheel = find_bone(block_models[BLOCK_CRANK], "wheel");
    if (crank_anim_count == 0 || wheel == -1) {
        return;
    }
    ModelAnimation turn = crank_anims[0];
    Quaternion rest = turn.keyframePoses[0][wheel].rotation;
    Vector3 spin_axis = { 0.0f, 1.0f, 0.0f };
    float last_frame = (float)(turn.keyframeCount - 1);

    for (int frame = 0; frame < turn.keyframeCount; frame++) {
        float t = (float)frame / last_frame;
        float eased = t * t * (3.0f - 2.0f * t);
        float angle = -2.0f * PI * eased;
        Quaternion spin = QuaternionFromAxisAngle(spin_axis, angle);
        turn.keyframePoses[frame][wheel].rotation = QuaternionMultiply(rest, spin);
    }
}

void block_render_load(const char *world_dir)
{
    for (int i = 0; i < BLOCK_COUNT; i++) {
        if (BLOCK_MODEL_PATHS[i] != NULL) {
            const char *path = asset_for_world(world_dir, BLOCK_MODEL_PATHS[i]);
            if (i == BLOCK_ICE && !FileExists(path)) {
                path = asset_for_world(world_dir, BLOCK_MODEL_PATHS[BLOCK_GROUND]);
                ice_is_fallback = true;
            } else if (i == BLOCK_ICE) {
                ice_is_fallback = false;
            }
            platform_is_fallback = i == BLOCK_PLATFORM ? !FileExists(path) : platform_is_fallback;
            if (i == BLOCK_PLATFORM && platform_is_fallback) {
                path = asset_for_world(world_dir, BLOCK_MODEL_PATHS[BLOCK_GROUND]);
            }
            block_models[i] = LoadModel(path);
            lighting_apply(&block_models[i]);
        }
    }
    for (int m = 1; m < MATERIAL_COUNT; m++) {
        const char *path = asset_for_world(world_dir, MATERIAL_PATHS[m]);
        material_loaded[m] = FileExists(path);
        if (material_loaded[m]) {
            material_models[m] = LoadModel(path);
            lighting_apply(&material_models[m]);
        }
    }
    seed_pedestal = LoadModel(PEDESTAL_MODEL_PATH);
    lighting_apply(&seed_pedestal);
    crank_anims = LoadModelAnimations(CRANK_MODEL_PATH, &crank_anim_count);
    rebuild_wheel_spin();
    block_render_set_crank_progress(0.0f);
    reward_anims = LoadModelAnimations(REWARD_MODEL_PATH, &reward_anim_count);
    for (int i = 0; i < reward_anim_count; i++) {
        if (strcmp(reward_anims[i].name, "Idle") == 0) {
            reward_idle_index = i;
        }
        if (strcmp(reward_anims[i].name, "Collect") == 0) {
            reward_collect_index = i;
        }
    }
}

void block_render_update(void)
{
    int index = reward_collecting ? reward_collect_index : reward_idle_index;
    if (index == -1) {
        reward_collect_done = reward_collecting;
        return;
    }
    ModelAnimation anim = reward_anims[index];
    float last_frame = (float)(anim.keyframeCount - 1);
    reward_frame += GetFrameTime() * ANIM_FPS;
    if (reward_collecting && reward_frame >= last_frame) {
        reward_frame = last_frame;
        reward_collect_done = true;
    }
    while (reward_frame > last_frame) {
        reward_frame -= last_frame;
    }
    UpdateModelAnimation(block_models[BLOCK_STAR], anim, reward_frame);
}

void block_render_reward_collect(void)
{
    reward_collecting = true;
    reward_collect_done = false;
    reward_frame = 0.0f;
}

bool block_render_reward_collected(void)
{
    return reward_collect_done;
}

void block_render_reward_reset(void)
{
    reward_collecting = false;
    reward_collect_done = false;
    reward_frame = 0.0f;
}

void block_render_unload(void)
{
    for (int i = 0; i < BLOCK_COUNT; i++) {
        if (BLOCK_MODEL_PATHS[i] != NULL) {
            UnloadModel(block_models[i]);
        }
    }
    for (int m = 1; m < MATERIAL_COUNT; m++) {
        if (material_loaded[m]) {
            UnloadModel(material_models[m]);
            material_loaded[m] = false;
        }
    }
    UnloadModel(seed_pedestal);
    UnloadModelAnimations(reward_anims, reward_anim_count);
    UnloadModelAnimations(crank_anims, crank_anim_count);
}

static void draw_reward_shadow(Vector3 center)
{
    Vector3 position;
    position.x = center.x;
    position.y = center.y - 0.49f;
    position.z = center.z;
    Color shadow_color = Fade(BLACK, 0.25f);

    DrawCylinder(position, 0.22f, 0.22f, 0.005f, 16, shadow_color);
}

static void draw_model(Model model, Vector3 center, float angle, float size, Color tint)
{
    Vector3 base;
    base.x = center.x;
    base.y = center.y - 0.5f;
    base.z = center.z;

    Vector3 axis;
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;

    Vector3 scale;
    scale.x = size;
    scale.y = size;
    scale.z = size;

    DrawModelEx(model, base, axis, angle, scale, tint);
}

void block_render_set_crank_glow(const GridPos *cell)
{
    crank_glowing = cell != NULL;
    if (cell != NULL) {
        crank_glow_cell = *cell;
    }
}

void block_render_set_crank_progress(float progress)
{
    if (crank_anim_count == 0) {
        return;
    }
    ModelAnimation turn = crank_anims[0];
    float frame = progress * (float)(turn.keyframeCount - 1);
    UpdateModelAnimation(block_models[BLOCK_CRANK], turn, frame);
}

static float crank_model_angle(Direction wheel_side)
{
    static const float angles[] = {
        [DIR_NORTH] = 0.0f,
        [DIR_WEST]  = 90.0f,
        [DIR_SOUTH] = 180.0f,
        [DIR_EAST]  = 270.0f,
    };

    return angles[wheel_side];
}

void draw_block(int x, int y, int z, Cell cell)
{
    draw_block_material(x, y, z, cell, 0);
}

void draw_block_material(int x, int y, int z, Cell cell, int material)
{
    Vector3 center = { .x = x, .y = y, .z = z };

    if (cell.type == BLOCK_GROUND && material > 0 && material < MATERIAL_COUNT && material_loaded[material]) {
        lighting_set_detail(true);
        draw_model(material_models[material], center, 0.0f, 1.0f, WHITE);
        lighting_set_detail(false);
        return;
    }
    draw_block_at(center, cell);
}

void draw_block_at(Vector3 center, Cell cell)
{
    float oriented_angle = direction_to_rotation_angle(cell.dir) + MODEL_FACING_OFFSET;

    switch (cell.type) {
    case BLOCK_GROUND:
        lighting_set_cliff(true);
        draw_model(block_models[cell.type], center, 0.0f, 1.0f, WHITE);
        lighting_set_cliff(false);
        break;
    case BLOCK_ICE:
        lighting_set_gloss(true);
        draw_model(block_models[cell.type], center, 0.0f, 1.0f, ice_is_fallback ? ICE_FALLBACK_TINT : WHITE);
        lighting_set_gloss(false);
        break;
    case BLOCK_CRATE:
        draw_model(block_models[cell.type], center, 0.0f, 1.0f, WHITE);
        break;
    case BLOCK_STAIRS:
    case BLOCK_LADDER:
        draw_model(block_models[cell.type], center, oriented_angle, 1.0f, WHITE);
        break;
    case BLOCK_STAR:
        draw_reward_shadow(center);
        star_center = center;
        star_drawn = true;
        if (!reward_collecting) { /* the pedestal would poke through Sprout's feet while he celebrates */
            draw_model(seed_pedestal, (Vector3){ center.x, center.y + PEDESTAL_LIFT, center.z }, 0.0f, 1.0f, WHITE);
        }
        draw_model(block_models[cell.type], center, 0.0f, SEED_SCALE, WHITE);
        break;
    case BLOCK_PLATFORM:
        lighting_set_detail(true);
        draw_model(block_models[BLOCK_PLATFORM], center, 0.0f, 1.0f, platform_is_fallback ? BLOCK_INFO[cell.type].color : WHITE);
        lighting_set_detail(false);
        break;
    case BLOCK_CRANK:
        if (crank_glowing && (int)center.x == crank_glow_cell.x && (int)center.y == crank_glow_cell.y && (int)center.z == crank_glow_cell.z) {
            lighting_set_rim_boost(CRANK_GLOW_BASE + CRANK_GLOW_PULSE * sinf((float)GetTime() * CRANK_GLOW_SPEED));
        }
        draw_model(block_models[cell.type], center, crank_model_angle(cell.dir), CRANK_SCALE, WHITE);
        lighting_set_rim_boost(0.0f);
        break;
    case BLOCK_TOGGLE:
        switch_render_draw_toggle(center);
        break;
    case BLOCK_EMPTY:
    case BLOCK_PROP:
    case BLOCK_COUNT:
        break;
    }
}

/* Additive gold beam over the seed, drawn after the opaque pass; it fades out as Sprout comes within a cell or two. */
void block_render_draw_beam(Vector3 camera_position, Vector3 player_position)
{
    if (!star_drawn) {
        return;
    }
    star_drawn = false;
    float near = Vector3Distance(star_center, player_position);
    float fade = Clamp((near - BEAM_FADE_NEAR) / (BEAM_FADE_FAR - BEAM_FADE_NEAR), 0.0f, 1.0f);
    if (fade <= 0.0f) {
        return;
    }
    Vector3 to_camera = Vector3Subtract(camera_position, star_center);
    Vector3 side = Vector3Normalize(Vector3CrossProduct((Vector3){ 0.0f, 1.0f, 0.0f }, to_camera));
    Vector3 left = Vector3Scale(side, -BEAM_HALF_WIDTH);
    Vector3 right = Vector3Scale(side, BEAM_HALF_WIDTH);
    Vector3 bottom = { star_center.x, star_center.y - 0.2f, star_center.z };
    Vector3 top = { bottom.x, bottom.y + BEAM_HEIGHT, bottom.z };
    unsigned char core = (unsigned char)(255.0f * BEAM_ALPHA * fade);

    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    BeginBlendMode(BLEND_ADDITIVE);
    rlSetTexture(rlGetTextureIdDefault());
    rlBegin(RL_QUADS);
    for (int half = 0; half < 2; half++) {
        Vector3 edge = half == 0 ? left : right;
        rlColor4ub(255, 176, 40, 0);
        rlVertex3f(bottom.x + edge.x, bottom.y, bottom.z + edge.z);
        rlColor4ub(255, 176, 40, core);
        rlVertex3f(bottom.x, bottom.y, bottom.z);
        rlColor4ub(255, 176, 40, 0);
        rlVertex3f(top.x, top.y, top.z);
        rlColor4ub(255, 176, 40, 0);
        rlVertex3f(top.x + edge.x, top.y, top.z + edge.z);
    }
    rlEnd();
    rlSetTexture(0);
    EndBlendMode();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}
