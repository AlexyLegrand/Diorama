#include <stdbool.h>
#include "render/dressing.h"
#include "render/lighting.h"
#include "core/asset_path.h"

static const char *FRINGE_PATH = "assets/vegetation/grass_fringe.glb";
static const char *TUFT_PATH = "assets/vegetation/grass_tuft.glb";
static const char *ICICLES_PATH = "assets/vegetation/icicles.glb"; /* only exists in snowy worlds */
static const float ICICLE_CHANCE = 0.65f;
static const float ICICLE_EDGE = 0.36f;
static const float BASE_ICICLE_DROP = 2.5f; /* island_base BASE_DEPTH: y = 0 icicles hang from the base bottom */
static const float FLOOR_OFFSET = 0.5f;
static const float TUFT_CHANCE = 0.3f;
static const float TUFT_SCALE = 0.75f;
static const float TUFT_SPREAD = 0.3f;

static const int SIDE_DX[4] = { 0, 1, 0, -1 };
static const int SIDE_DZ[4] = { 1, 0, -1, 0 };
static const float SIDE_ANGLE[4] = { 0.0f, 90.0f, 180.0f, 270.0f };

static Model fringe;
static Model tuft;
static Model icicles;
static bool has_icicles;

void dressing_load(const char *world_dir)
{
    fringe = LoadModel(asset_for_world(world_dir, FRINGE_PATH));
    tuft = LoadModel(asset_for_world(world_dir, TUFT_PATH));
    const char *icicles_path = asset_for_world(world_dir, ICICLES_PATH);
    has_icicles = FileExists(icicles_path);
    if (has_icicles) {
        icicles = LoadModel(icicles_path);
        has_icicles = IsModelValid(icicles);
        if (has_icicles) {
            lighting_apply(&icicles);
        }
    }
    if (IsModelValid(fringe)) {
        lighting_apply(&fringe);
    }
    if (IsModelValid(tuft)) {
        lighting_apply(&tuft);
    }
}

void dressing_unload(void)
{
    if (has_icicles) {
        UnloadModel(icicles);
        has_icicles = false;
    }
    if (IsModelValid(fringe)) {
        UnloadModel(fringe);
    }
    if (IsModelValid(tuft)) {
        UnloadModel(tuft);
    }
}

static unsigned int cell_hash(int x, int y, int z)
{
    unsigned int h = (unsigned int)(x * 73856093) ^ (unsigned int)(y * 19349663) ^ (unsigned int)(z * 83492791);

    h ^= h >> 13;
    h *= 0x5bd1e995u;
    return h ^ (h >> 15);
}

static float hash_unit(unsigned int h)
{
    return (float)(h & 0xffffu) / 65535.0f;
}

static bool in_level(const Level *level, int x, int y, int z)
{
    return x >= 0 && x < level->width && y >= 0 && y < level->height && z >= 0 && z < level->depth;
}

static bool open_air(const Level *level, int x, int y, int z)
{
    return !in_level(level, x, y, z) || level->cells[y][x][z].type == BLOCK_EMPTY;
}

static bool same_cell(GridPos a, int x, int y, int z)
{
    return a.x == x && a.y == y && a.z == z;
}

static bool reserved(const Level *level, int x, int y, int z)
{
    if ((level->start_x == x && level->start_y == y && level->start_z == z)
        || (level->has_portal_next && same_cell(level->portal_next, x, y, z))
        || (level->has_portal_prev && same_cell(level->portal_prev, x, y, z))) {
        return true;
    }
    for (int i = 0; i < level->entrance_count; i++) {
        if (same_cell(level->entrances[i], x, y, z)) {
            return true;
        }
    }
    for (int i = 0; i < level->collectible_count; i++) {
        if (same_cell(level->collectibles[i], x, y, z)) {
            return true;
        }
    }
    for (int i = 0; i < level->decor_count; i++) {
        if (same_cell(level->decor[i].pos, x, y, z)) {
            return true;
        }
    }
    return false;
}

static void draw_fringes(const Level *level, int x, int y, int z)
{
    Vector3 base = { (float)x, y - FLOOR_OFFSET, (float)z };

    for (int side = 0; side < 4; side++) {
        int nx = x + SIDE_DX[side];
        int nz = z + SIDE_DZ[side];
        if (open_air(level, nx, y, nz)) {
            DrawModelEx(fringe, base, (Vector3){ 0.0f, 1.0f, 0.0f }, SIDE_ANGLE[side], (Vector3){ 1.0f, 1.0f, 1.0f }, WHITE);
        }
    }
}

static void draw_tuft(const Level *level, int x, int y, int z)
{
    unsigned int h = cell_hash(x, y, z);

    if (hash_unit(h) > TUFT_CHANCE || reserved(level, x, y + 1, z)) {
        return;
    }
    Vector3 position = {
        x + (hash_unit(h >> 7) - 0.5f) * 2.0f * TUFT_SPREAD,
        y + FLOOR_OFFSET,
        z + (hash_unit(h >> 11) - 0.5f) * 2.0f * TUFT_SPREAD,
    };
    float angle = hash_unit(h >> 3) * 360.0f;
    DrawModelEx(tuft, position, (Vector3){ 0.0f, 1.0f, 0.0f }, angle, (Vector3){ TUFT_SCALE, TUFT_SCALE, TUFT_SCALE }, WHITE);
}

/* Icicles hang under the edges of ground blocks that have nothing below them (the model hangs below its origin). */
static void draw_icicles(const Level *level, int x, int y, int z)
{
    float drop = 0.0f;

    if (y == 0) {
        drop = BASE_ICICLE_DROP; /* the base fills the open air below the y = 0 row */
    } else if (!open_air(level, x, y - 1, z)) {
        return;
    }
    for (int side = 0; side < 4; side++) {
        unsigned int h = cell_hash(x * 4 + side, y, z);
        if (!open_air(level, x + SIDE_DX[side], y, z + SIDE_DZ[side]) || hash_unit(h) > ICICLE_CHANCE) {
            continue;
        }
        Vector3 at = { x + SIDE_DX[side] * ICICLE_EDGE, y - FLOOR_OFFSET - drop, z + SIDE_DZ[side] * ICICLE_EDGE };
        DrawModelEx(icicles, at, (Vector3){ 0.0f, 1.0f, 0.0f }, hash_unit(h >> 5) * 360.0f, (Vector3){ 1.0f, 1.0f, 1.0f }, WHITE);
    }
}

void dressing_draw(const Level *level)
{
    if (!IsModelValid(fringe) || !IsModelValid(tuft)) {
        return;
    }
    for (int y = 0; y < level->height; y++) {
        for (int x = 0; x < level->width; x++) {
            for (int z = 0; z < level->depth; z++) {
                if (has_icicles && level->cells[y][x][z].type == BLOCK_GROUND) {
                    draw_icicles(level, x, y, z);
                }
                if (level->cells[y][x][z].type != BLOCK_GROUND || !open_air(level, x, y + 1, z)) {
                    continue;
                }
                if (level->material[y][x][z] != 0) {
                    continue;
                }
                draw_fringes(level, x, y, z);
                draw_tuft(level, x, y, z);
            }
        }
    }
}
