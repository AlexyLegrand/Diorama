#include <math.h>
#include "raylib.h"
#include "render/vegetation.h"
#include "render/lighting.h"
#include "core/asset_path.h"

static const char *VEGETATION_PATHS[VEG_COUNT] = {
    [VEG_TREE_ROUND] = "assets/vegetation/tree_round.glb",
    [VEG_TREE_PINE]  = "assets/vegetation/tree_pine.glb",
    [VEG_BUSH]       = "assets/vegetation/bush.glb",
    [VEG_FERN]       = "assets/vegetation/fern.glb",
    [VEG_GRASS]      = "assets/vegetation/grass_tuft.glb",
    [VEG_FLOWERS]    = "assets/vegetation/flowers.glb",
    [VEG_MUSHROOMS]  = "assets/vegetation/mushrooms.glb",
    [VEG_IVY]        = "assets/vegetation/ivy_wall.glb",
    [VEG_VINE]       = "assets/vegetation/vine_hanging.glb",
    [VEG_FENCE]      = "assets/props/fence.glb",
    [VEG_SIGN]       = "assets/props/sign.glb",
    [VEG_PILLAR]     = "assets/props/pillar.glb",
};

static const float SHADOW_RADIUS[VEG_COUNT] = {
    [VEG_TREE_ROUND] = 0.42f,
    [VEG_TREE_PINE]  = 0.40f,
    [VEG_BUSH]       = 0.36f,
    [VEG_FERN]       = 0.32f,
    [VEG_GRASS]      = 0.12f,
    [VEG_FLOWERS]    = 0.18f,
    [VEG_MUSHROOMS]  = 0.16f,
    [VEG_SIGN]       = 0.25f,
    [VEG_PILLAR]     = 0.32f,
};
static const float SHADOW_LIFT = 0.01f;
static const float SHADOW_THICKNESS = 0.005f;
static const float SHADOW_ALPHA = 0.28f;
static const int SHADOW_SLICES = 16;

static const float ANIM_FPS = 60.0f;
static const float HALF_CELL = 0.5f;
static const float QUARTER_TURN = 90.0f;
static const unsigned int PHASE_SEED_X = 73856093u;
static const unsigned int PHASE_SEED_Y = 19349663u;
static const unsigned int PHASE_SEED_Z = 83492791u;

static Model models[VEG_COUNT];
static ModelAnimation *anims[VEG_COUNT];
static int anim_counts[VEG_COUNT];

void vegetation_load(const char *world_dir)
{
    for (int i = 0; i < VEG_COUNT; i++) {
        const char *path = asset_for_world(world_dir, VEGETATION_PATHS[i]);
        models[i] = LoadModel(path);
        lighting_apply(&models[i]);
        anims[i] = LoadModelAnimations(path, &anim_counts[i]);
    }
}

void vegetation_unload(void)
{
    for (int i = 0; i < VEG_COUNT; i++) {
        UnloadModelAnimations(anims[i], anim_counts[i]);
        UnloadModel(models[i]);
    }
}

static unsigned int cell_hash(GridPos p)
{
    return ((unsigned int)p.x * PHASE_SEED_X) ^ ((unsigned int)p.y * PHASE_SEED_Y) ^ ((unsigned int)p.z * PHASE_SEED_Z);
}

static bool is_wall_plant(Vegetation kind)
{
    return kind == VEG_IVY || kind == VEG_VINE;
}

static bool side_is_open(const Level *level, GridPos p, int dx, int dz)
{
    int x = p.x + dx;
    int z = p.z + dz;
    bool inside = x >= 0 && x < level->width && z >= 0 && z < level->depth;

    return !inside || level->cells[p.y][x][z].type == BLOCK_EMPTY;
}

void vegetation_update(void)
{
    for (int i = 0; i < VEG_COUNT; i++) {
        if (anim_counts[i] == 0) {
            continue;
        }
        ModelAnimation sway = anims[i][0];
        int frame = (int)fmodf((float)GetTime() * ANIM_FPS, (float)sway.keyframeCount);
        UpdateModelAnimation(models[i], sway, frame);
    }
}

static void draw_shadow(Vegetation kind, GridPos p)
{
    float radius = SHADOW_RADIUS[kind];
    if (radius <= 0.0f) {
        return;
    }
    Vector3 floor = { (float)p.x, (float)p.y - HALF_CELL + SHADOW_LIFT, (float)p.z };
    DrawCylinder(floor, radius, radius, SHADOW_THICKNESS, SHADOW_SLICES, Fade(BLACK, SHADOW_ALPHA));
}

static void draw_at(Vegetation kind, GridPos p, float angle)
{
    Vector3 base = { (float)p.x, (float)p.y - HALF_CELL, (float)p.z };

    DrawModelEx(models[kind], base, (Vector3){ 0.0f, 1.0f, 0.0f }, angle, (Vector3){ 1.0f, 1.0f, 1.0f }, WHITE);
}

static void draw_wall_plant(const Level *level, Vegetation kind, GridPos p)
{
    static const struct { int dx; int dz; float angle; } SIDES[] = {
        {  0,  1, 0.0f },
        {  1,  0, 90.0f },
        {  0, -1, 180.0f },
        { -1,  0, 270.0f },
    };

    for (int i = 0; i < 4; i++) {
        if (side_is_open(level, p, SIDES[i].dx, SIDES[i].dz)) {
            draw_at(kind, p, SIDES[i].angle);
        }
    }
}

/* Side order: south, east, north, west (matches the wall plants: yaw 0, 90, 180, 270). */
static const struct { int dx; int dz; float angle; } SIDES[4] = {
    { 0, 1, 0.0f }, { 1, 0, 90.0f }, { 0, -1, 180.0f }, { -1, 0, 270.0f },
};
static const float FENCE_OFFSET = 0.46f;

static bool cell_solid(const Level *level, int x, int y, int z)
{
    if (x < 0 || x >= level->width || y < 0 || y >= level->height || z < 0 || z >= level->depth) {
        return false;
    }
    return BLOCK_INFO[level->cells[y][x][z].type].solid;
}

/* A fence stands on each side with a real drop: nothing solid beside it and nothing below the neighbor. */
static void draw_fence(const Level *level, GridPos p)
{
    for (int i = 0; i < 4; i++) {
        int nx = p.x + SIDES[i].dx;
        int nz = p.z + SIDES[i].dz;
        bool inside = nx >= 0 && nx < level->width && nz >= 0 && nz < level->depth;
        bool below_empty = !inside || p.y == 0 || level->cells[p.y - 1][nx][nz].type == BLOCK_EMPTY;

        if (inside && cell_solid(level, nx, p.y, nz)) {
            continue;
        }
        if (below_empty) {
            Vector3 at = { p.x + SIDES[i].dx * FENCE_OFFSET, p.y - HALF_CELL, p.z + SIDES[i].dz * FENCE_OFFSET };
            DrawModelEx(models[VEG_FENCE], at, (Vector3){ 0.0f, 1.0f, 0.0f }, SIDES[i].angle, (Vector3){ 1.0f, 1.0f, 1.0f }, WHITE);
        }
    }
}

/* The sign faces the first side whose neighbor is standable (floor below, nothing solid in the cell). */
static float sign_angle(const Level *level, GridPos p)
{
    for (int i = 0; i < 4; i++) {
        int nx = p.x + SIDES[i].dx;
        int nz = p.z + SIDES[i].dz;
        bool inside = nx >= 0 && nx < level->width && nz >= 0 && nz < level->depth;
        if (inside && p.y > 0 && !cell_solid(level, nx, p.y, nz) && BLOCK_INFO[level->cells[p.y - 1][nx][nz].type].walkable_on) {
            return SIDES[i].angle;
        }
    }
    return 0.0f;
}

void vegetation_draw(const Level *level)
{
    for (int i = 0; i < level->decor_count; i++) {
        Decor decor = level->decor[i];
        unsigned int hash = cell_hash(decor.pos);

        if (is_wall_plant(decor.kind)) {
            draw_wall_plant(level, decor.kind, decor.pos);
        } else if (decor.kind == VEG_FENCE) {
            draw_fence(level, decor.pos);
        } else if (decor.kind == VEG_SIGN) {
            draw_shadow(decor.kind, decor.pos);
            draw_at(decor.kind, decor.pos, sign_angle(level, decor.pos));
        } else {
            draw_shadow(decor.kind, decor.pos);
            draw_at(decor.kind, decor.pos, (float)(hash % 4) * QUARTER_TURN);
        }
    }
}
