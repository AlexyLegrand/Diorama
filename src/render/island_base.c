#include <stdlib.h>
#include <string.h>
#include "render/island_base.h"
#include "render/lighting.h"

#define QUAD_VERTICES 4
#define QUAD_INDICES  6

/* Starts a little above the floor block bottom and a hair inside its sides, so no crack shows at the bevel. */
static const float BASE_TOP = -0.42f;
static const float BASE_HALF = 0.5f; /* full cell: a narrower column leaves a see-through slit between neighbours */
static const int SIDE_DX[4] = { 0, 1, 0, -1 };
static const int SIDE_DZ[4] = { 1, 0, -1, 0 };

static Model base_model;
static bool base_built;
static unsigned char footprint[LEVEL_MAX_WIDTH][LEVEL_MAX_DEPTH];
static int built_width;
static int built_depth;

static bool has_base(const Level *level, int x, int z)
{
    if (x < 0 || x >= level->width || z < 0 || z >= level->depth) {
        return false;
    }
    BlockType type = level->cells[0][x][z].type;

    return type == BLOCK_GROUND || type == BLOCK_ICE;
}

static void snapshot(const Level *level, unsigned char out[LEVEL_MAX_WIDTH][LEVEL_MAX_DEPTH])
{
    for (int x = 0; x < level->width; x++) {
        for (int z = 0; z < level->depth; z++) {
            out[x][z] = has_base(level, x, z);
        }
    }
}

static void unload_model(void)
{
    if (base_built) {
        UnloadModel(base_model);
        base_built = false;
    }
}

typedef struct {
    float *vertices;
    float *normals;
    unsigned short *indices;
    int vertex_count;
    int index_count;
} Builder;

static void add_quad(Builder *b, const Vector3 corners[4], Vector3 normal)
{
    int base = b->vertex_count;

    for (int i = 0; i < QUAD_VERTICES; i++) {
        float *v = &b->vertices[(base + i) * 3];
        float *n = &b->normals[(base + i) * 3];
        v[0] = corners[i].x;
        v[1] = corners[i].y;
        v[2] = corners[i].z;
        n[0] = normal.x;
        n[1] = normal.y;
        n[2] = normal.z;
    }
    static const int ORDER[QUAD_INDICES] = { 0, 1, 2, 0, 2, 3 };
    for (int i = 0; i < QUAD_INDICES; i++) {
        b->indices[b->index_count++] = (unsigned short)(base + ORDER[i]);
    }
    b->vertex_count += QUAD_VERTICES;
}

static void add_column(Builder *b, int x, int z)
{
    float top = BASE_TOP;
    float bottom = -0.5f - ISLAND_BASE_DEPTH;
    float x0 = x - BASE_HALF, x1 = x + BASE_HALF, z0 = z - BASE_HALF, z1 = z + BASE_HALF;
    /* counter-clockwise seen from outside; side order matches SIDE_DX / SIDE_DZ (south, east, north, west) */
    const Vector3 sides[4][4] = {
        { { x0, top, z1 }, { x0, bottom, z1 }, { x1, bottom, z1 }, { x1, top, z1 } },
        { { x1, top, z1 }, { x1, bottom, z1 }, { x1, bottom, z0 }, { x1, top, z0 } },
        { { x1, top, z0 }, { x1, bottom, z0 }, { x0, bottom, z0 }, { x0, top, z0 } },
        { { x0, top, z0 }, { x0, bottom, z0 }, { x0, bottom, z1 }, { x0, top, z1 } },
    };

    for (int side = 0; side < 4; side++) {
        int nx = x + SIDE_DX[side];
        int nz = z + SIDE_DZ[side];
        bool neighbor = nx >= 0 && nx < built_width && nz >= 0 && nz < built_depth && footprint[nx][nz];
        if (!neighbor) {
            add_quad(b, sides[side], (Vector3){ (float)SIDE_DX[side], 0.0f, (float)SIDE_DZ[side] });
        }
    }
    const Vector3 floor_quad[4] = { { x0, bottom, z0 }, { x1, bottom, z0 }, { x1, bottom, z1 }, { x0, bottom, z1 } };
    add_quad(b, floor_quad, (Vector3){ 0.0f, -1.0f, 0.0f });
}

static void build(const Level *level)
{
    int columns = 0;

    unload_model();
    memset(footprint, 0, sizeof(footprint));
    built_width = level->width;
    built_depth = level->depth;
    snapshot(level, footprint);
    for (int x = 0; x < built_width; x++) {
        for (int z = 0; z < built_depth; z++) {
            columns += footprint[x][z];
        }
    }
    if (columns == 0) {
        return;
    }
    int max_quads = columns * 5;
    Builder b = { 0 };
    Mesh mesh = { 0 };

    b.vertices = MemAlloc((unsigned)(max_quads * QUAD_VERTICES * 3) * sizeof(float));
    b.normals = MemAlloc((unsigned)(max_quads * QUAD_VERTICES * 3) * sizeof(float));
    b.indices = MemAlloc((unsigned)(max_quads * QUAD_INDICES) * sizeof(unsigned short));
    for (int x = 0; x < built_width; x++) {
        for (int z = 0; z < built_depth; z++) {
            if (footprint[x][z]) {
                add_column(&b, x, z);
            }
        }
    }
    mesh.vertexCount = b.vertex_count;
    mesh.triangleCount = b.index_count / 3;
    mesh.vertices = b.vertices;
    mesh.normals = b.normals;
    mesh.indices = b.indices;
    UploadMesh(&mesh, false);
    base_model = LoadModelFromMesh(mesh);
    lighting_apply(&base_model);
    base_built = true;
}

void island_base_draw(const Level *level)
{
    unsigned char now[LEVEL_MAX_WIDTH][LEVEL_MAX_DEPTH] = { { 0 } };

    snapshot(level, now);
    if (!base_built || level->width != built_width || level->depth != built_depth
        || memcmp(now, footprint, sizeof(now)) != 0) {
        build(level);
    }
    if (!base_built) {
        return;
    }
    lighting_set_cliff(true);
    DrawModel(base_model, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
    lighting_set_cliff(false);
}

void island_base_unload(void)
{
    unload_model();
}
