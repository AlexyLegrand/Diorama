#include <math.h>
#include "core/camera.h"
#include "core/settings.h"
#include "raymath.h"

#define YAW_STEP_ANGLE   (45.0f * DEG2RAD)
#define PITCH_STEP_COUNT 3
#define SPRING_OMEGA     14.0f /* damping ratio 0.75 gives about 3 percent overshoot */
#define SPRING_DAMPING   0.75f
#define SPRING_MAX_DT    0.033f
#define SHAKE_DURATION   0.15f
#define SHAKE_AMPLITUDE  0.04f
#define SHAKE_FREQUENCY  90.0f
#define ZOOM_SPEED       1.0f
#define DISTANCE_MIN     CAMERA_DISTANCE_MIN
#define DISTANCE_MAX     30.0f
#define DISTANCE_DEFAULT 12.0f
#define FOV_DEGREES      45.0f
#define FRAME_FILL       0.70f
#define FRAME_SPHERE_TIGHTEN 0.78f /* a box fills less of its bounding sphere than the sphere itself */

static const float PITCH_ANGLES[PITCH_STEP_COUNT] = {
    10.0f * DEG2RAD,
    45.0f * DEG2RAD,
    80.0f * DEG2RAD,
};

OrbitCamera orbit_camera_init(Vector3 target)
{
    OrbitCamera oc;

    oc.target = target;
    oc.yaw_step = 1;
    oc.pitch_step = 1;
    oc.yaw = oc.yaw_step * YAW_STEP_ANGLE;
    oc.pitch = PITCH_ANGLES[oc.pitch_step];
    oc.distance = DISTANCE_DEFAULT;
    oc.distance_goal = DISTANCE_DEFAULT;
    oc.distance_velocity = 0.0f;
    oc.yaw_velocity = 0.0f;
    oc.pitch_velocity = 0.0f;
    return oc;
}

static float shake_left;

static void spring_step(float *value, float *velocity, float target, float dt)
{
    float accel = SPRING_OMEGA * SPRING_OMEGA * (target - *value) - 2.0f * SPRING_DAMPING * SPRING_OMEGA * *velocity;

    *velocity += accel * dt;
    *value += *velocity * dt;
}

void camera_shake(void)
{
    shake_left = settings_camera_shake() ? SHAKE_DURATION : 0.0f;
}

void orbit_camera_update(OrbitCamera *oc)
{
    if (IsKeyPressed(KEY_LEFT)) {
        oc->yaw_step--;
    }
    if (IsKeyPressed(KEY_RIGHT)) {
        oc->yaw_step++;
    }
    if (IsKeyPressed(KEY_UP) && oc->pitch_step < PITCH_STEP_COUNT - 1) {
        oc->pitch_step++;
    }
    if (IsKeyPressed(KEY_DOWN) && oc->pitch_step > 0) {
        oc->pitch_step--;
    }

    float wheel = GetMouseWheelMove();
    orbit_camera_set_goal(oc, oc->distance_goal - wheel * ZOOM_SPEED);

    float target_yaw = oc->yaw_step * YAW_STEP_ANGLE;
    float target_pitch = PITCH_ANGLES[oc->pitch_step];
    float dt = fminf(GetFrameTime(), SPRING_MAX_DT);
    spring_step(&oc->yaw, &oc->yaw_velocity, target_yaw, dt);
    spring_step(&oc->pitch, &oc->pitch_velocity, target_pitch, dt);
    spring_step(&oc->distance, &oc->distance_velocity, oc->distance_goal, dt);
    shake_left = fmaxf(0.0f, shake_left - dt);
}

void orbit_camera_set_goal(OrbitCamera *oc, float distance)
{
    oc->distance_goal = Clamp(distance, DISTANCE_MIN, DISTANCE_MAX);
}

void orbit_camera_fit(OrbitCamera *oc, Vector3 size)
{
    float radius = Vector3Length(size) / 2.0f;
    float fit = radius / sinf(FOV_DEGREES * DEG2RAD / 2.0f);

    oc->distance = Clamp(fit, DISTANCE_DEFAULT, DISTANCE_MAX);
    oc->distance_goal = oc->distance;
    oc->distance_velocity = 0.0f;
}

/* The farthest occupied corner from the target sets the sphere to frame, so no yaw or pitch clips the island. */
void orbit_camera_fit_bounds(OrbitCamera *oc, Vector3 min, Vector3 max)
{
    float dx = fmaxf(fabsf(max.x + 0.5f - oc->target.x), fabsf(min.x - 0.5f - oc->target.x));
    float dy = fmaxf(fabsf(max.y + 0.5f - oc->target.y), fabsf(min.y - 0.5f - oc->target.y));
    float dz = fmaxf(fabsf(max.z + 0.5f - oc->target.z), fabsf(min.z - 0.5f - oc->target.z));
    float radius = sqrtf(dx * dx + dy * dy + dz * dz);

    oc->distance = Clamp(radius * FRAME_SPHERE_TIGHTEN / (FRAME_FILL * tanf(FOV_DEGREES * DEG2RAD / 2.0f)), DISTANCE_MIN, DISTANCE_MAX);
    oc->distance_goal = oc->distance;
    oc->distance_velocity = 0.0f;
}

float orbit_camera_snapped_yaw(const OrbitCamera *oc)
{
    return oc->yaw_step * YAW_STEP_ANGLE;
}

Camera3D orbit_camera_to_raylib(const OrbitCamera *oc)
{
    float cos_pitch = cosf(oc->pitch);
    float horizontal = oc->distance * cos_pitch;
    Camera3D camera;

    camera.position.x = oc->target.x + horizontal * cosf(oc->yaw);
    camera.position.y = oc->target.y + oc->distance * sinf(oc->pitch);
    camera.position.z = oc->target.z + horizontal * sinf(oc->yaw);
    camera.target = oc->target;
    if (shake_left > 0.0f) {
        float t = (float)GetTime() * SHAKE_FREQUENCY;
        float amount = SHAKE_AMPLITUDE * shake_left / SHAKE_DURATION;
        Vector3 jitter = { sinf(t) * amount, cosf(t * 1.3f) * amount, 0.0f };
        camera.position = Vector3Add(camera.position, jitter);
        camera.target = Vector3Add(camera.target, jitter);
    }
    camera.up.x = 0.0f;
    camera.up.y = 1.0f;
    camera.up.z = 0.0f;
    camera.fovy = FOV_DEGREES;
    camera.projection = CAMERA_PERSPECTIVE;
    return camera;
}
