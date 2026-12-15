#include "render/shadow.h"
#include "render/lighting.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>

static const int SHADOW_SIZE = 2048;
static const float LIGHT_DISTANCE = 30.0f;
static const float RADIUS_MARGIN = 1.15f;

static RenderTexture2D shadow_map;
static Matrix light_vp;
static bool ready;

void shadow_load(void)
{
    shadow_map.id = rlLoadFramebuffer();
    shadow_map.texture.width = SHADOW_SIZE;
    shadow_map.texture.height = SHADOW_SIZE;
    if (shadow_map.id == 0) {
        return;
    }
    rlEnableFramebuffer(shadow_map.id);
    shadow_map.depth.id = rlLoadTextureDepth(SHADOW_SIZE, SHADOW_SIZE, false);
    shadow_map.depth.width = SHADOW_SIZE;
    shadow_map.depth.height = SHADOW_SIZE;
    shadow_map.depth.format = 19;
    shadow_map.depth.mipmaps = 1;
    rlFramebufferAttach(shadow_map.id, shadow_map.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
    ready = rlFramebufferComplete(shadow_map.id);
    rlDisableFramebuffer();
    if (!ready) {
        TraceLog(LOG_WARNING, "SHADOW: framebuffer incomplete, shadows disabled");
    }
}

void shadow_unload(void)
{
    if (shadow_map.id > 0) {
        rlUnloadFramebuffer(shadow_map.id);
    }
}

void shadow_begin(Vector3 center, float radius)
{
    if (!ready) {
        return;
    }
    Vector3 direction = lighting_sun_direction();
    Camera3D light = {
        .position = Vector3Add(center, Vector3Scale(direction, LIGHT_DISTANCE)),
        .target = center,
        .up = { 0.0f, 1.0f, 0.0f },
        .fovy = 2.0f * radius * RADIUS_MARGIN,
        .projection = CAMERA_ORTHOGRAPHIC,
    };

    lighting_set_shadow(false, MatrixIdentity(), 0, SHADOW_SIZE);
    lighting_set_depth_only(true);
    BeginTextureMode(shadow_map);
    ClearBackground(WHITE);
    /* Default clip planes (0.05..4000) make the normalized-depth bias worth metres; fit them to the scene. */
    double near_plane = fmax(0.1, LIGHT_DISTANCE - radius * RADIUS_MARGIN * 1.5f);
    rlSetClipPlanes(near_plane, LIGHT_DISTANCE + radius * RADIUS_MARGIN * 1.5f);
    BeginMode3D(light);
    rlSetClipPlanes(RL_CULL_DISTANCE_NEAR, RL_CULL_DISTANCE_FAR);
    light_vp = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
}

void shadow_end(void)
{
    if (!ready) {
        return;
    }
    EndMode3D();
    EndTextureMode();
    lighting_set_depth_only(false);
}

void shadow_apply(void)
{
    lighting_set_shadow(ready, light_vp, shadow_map.depth.id, SHADOW_SIZE);
}
