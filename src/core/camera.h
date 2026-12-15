#ifndef CAMERA_H
#define CAMERA_H

#include "raylib.h"

#define CAMERA_DISTANCE_MIN 4.0f

typedef struct {
    Vector3 target;
    int yaw_step;
    int pitch_step;
    float yaw;
    float pitch;
    float distance;
    float distance_goal; /* distance springs toward it; the wheel edits it */
    float distance_velocity;
    float yaw_velocity;
    float pitch_velocity;
} OrbitCamera;

OrbitCamera orbit_camera_init(Vector3 target);

void orbit_camera_update(OrbitCamera *oc);

/* Sets where the distance spring settles (clamped). */
void orbit_camera_set_goal(OrbitCamera *oc, float distance);

void orbit_camera_fit(OrbitCamera *oc, Vector3 size);

void orbit_camera_fit_bounds(OrbitCamera *oc, Vector3 min, Vector3 max);

float orbit_camera_snapped_yaw(const OrbitCamera *oc);

/* Short screen shake (crate lands, platform stops). Does nothing when the setting is off. */
void camera_shake(void);

Camera3D orbit_camera_to_raylib(const OrbitCamera *oc);

#endif
