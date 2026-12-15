#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>
#include "core/i18n.h"

typedef enum {
    ACTION_UP,
    ACTION_DOWN,
    ACTION_LEFT,
    ACTION_RIGHT,
    ACTION_RESTART,
    ACTION_CAMERA_VIEW,
    ACTION_COUNT
} Action;

typedef enum {
    VOLUME_MUSIC,
    VOLUME_SFX,
    VOLUME_COUNT
} VolumeKind;

void settings_load(void);

void settings_save(void);

/* Test runs: defaults only, settings.dat and progress.dat are neither read nor written. */
void settings_set_ephemeral(bool on);

bool settings_is_ephemeral(void);

int settings_key(Action action);

void settings_set_key(Action action, int key);

void settings_reset_keys(void);

float settings_volume(VolumeKind kind);

void settings_change_volume(VolumeKind kind, float delta);

void settings_toggle_fullscreen(void);

bool settings_show_fps(void);

void settings_toggle_show_fps(void);

bool settings_mouse_enabled(void);

void settings_toggle_mouse(void);

bool settings_camera_shake(void);

void settings_toggle_camera_shake(void);

const char *settings_action_name(Action action);

Language settings_language(void);

void settings_toggle_language(void);

const char *settings_key_name(int key);

#endif
