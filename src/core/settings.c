#include <ctype.h>
#include <string.h>
#include "raylib.h"
#include "core/settings.h"

const char *glfwGetKeyName(int key, int scancode);

#define SETTINGS_VERSION 7
#define SETTINGS_VERSION_NO_VIEW_KEY 6
#define LEGACY_ACTION_COUNT 5 /* actions before the camera view key */
#define SETTINGS_VERSION_NO_SHAKE 5
#define SETTINGS_VERSION_NO_LANGUAGE 4
#define SETTINGS_VERSION_ONE_VOLUME 3
#define SETTINGS_VERSION_NO_MOUSE 2

static const char *SETTINGS_PATH = "settings.dat";
static bool _ephemeral;
static const float DEFAULT_VOLUME = 0.8f;
static const int DEFAULT_KEYS[ACTION_COUNT] = {
    [ACTION_UP] = KEY_W,
    [ACTION_DOWN] = KEY_S,
    [ACTION_LEFT] = KEY_A,
    [ACTION_RIGHT] = KEY_D,
    [ACTION_RESTART] = KEY_R,
    [ACTION_CAMERA_VIEW] = KEY_C,
};
static const TextId ACTION_NAMES[ACTION_COUNT] = {
    [ACTION_UP] = TXT_ACTION_UP,
    [ACTION_DOWN] = TXT_ACTION_DOWN,
    [ACTION_LEFT] = TXT_ACTION_LEFT,
    [ACTION_RIGHT] = TXT_ACTION_RIGHT,
    [ACTION_RESTART] = TXT_ACTION_RESTART,
    [ACTION_CAMERA_VIEW] = TXT_ACTION_VIEW,
};
static const int KEY_CODE_MAX = 512;

typedef struct {
    int version;
    float volumes[VOLUME_COUNT];
    bool fullscreen;
    bool show_fps;
    int keys[ACTION_COUNT];
    bool mouse;
    int language;
    bool camera_shake;
} Settings;

/* Layout of settings.dat before the camera view key (version 6). */
typedef struct {
    int version;
    float volumes[VOLUME_COUNT];
    bool fullscreen;
    bool show_fps;
    int keys[LEGACY_ACTION_COUNT];
    bool mouse;
    int language;
    bool camera_shake;
} SettingsNoViewKey;

/* Layout of settings.dat before the camera shake option (version 5). */
typedef struct {
    int version;
    float volumes[VOLUME_COUNT];
    bool fullscreen;
    bool show_fps;
    int keys[LEGACY_ACTION_COUNT];
    bool mouse;
    int language;
} SettingsNoShake;

typedef struct {
    int version;
    float volumes[VOLUME_COUNT];
    bool fullscreen;
    bool show_fps;
    int keys[LEGACY_ACTION_COUNT];
    bool mouse;
} SettingsNoLanguage;

typedef struct {
    int version;
    float volume;
    bool fullscreen;
    bool show_fps;
    int keys[LEGACY_ACTION_COUNT];
    bool mouse;
} SettingsOneVolume;

/* Layout of settings.dat before the mouse option (version 2), kept to migrate it. */
typedef struct {
    int version;
    float volume;
    bool fullscreen;
    bool show_fps;
    int keys[LEGACY_ACTION_COUNT];
} SettingsNoMouse;

static Settings _settings;

static void reset_defaults(void)
{
    _settings.version = SETTINGS_VERSION;
    for (int i = 0; i < VOLUME_COUNT; i++) {
        _settings.volumes[i] = DEFAULT_VOLUME;
    }
    _settings.fullscreen = false;
    _settings.show_fps = false;
    memcpy(_settings.keys, DEFAULT_KEYS, sizeof(_settings.keys));
    _settings.mouse = true;
    _settings.language = LANG_FR;
    _settings.camera_shake = true;
}

static bool is_valid(const Settings *s)
{
    if (s->version != SETTINGS_VERSION || s->language < 0 || s->language >= LANG_COUNT) {
        return false;
    }
    for (int i = 0; i < VOLUME_COUNT; i++) {
        if (s->volumes[i] < 0.0f || s->volumes[i] > 1.0f) {
            return false;
        }
    }
    for (int i = 0; i < ACTION_COUNT; i++) {
        if (s->keys[i] <= KEY_NULL || s->keys[i] >= KEY_CODE_MAX) {
            return false;
        }
    }
    return true;
}

/* Reads any older layout into the version 6 one (missing options get their defaults). */
static bool read_legacy(const unsigned char *data, int size, SettingsNoViewKey *v6)
{
    int version = size >= (int)sizeof(int) ? *(const int *)data : 0;

    memset(v6, 0, sizeof(*v6));
    v6->version = SETTINGS_VERSION_NO_VIEW_KEY;
    for (int i = 0; i < VOLUME_COUNT; i++) {
        v6->volumes[i] = DEFAULT_VOLUME;
    }
    memcpy(v6->keys, DEFAULT_KEYS, sizeof(v6->keys));
    v6->mouse = true;
    v6->language = LANG_FR;
    v6->camera_shake = true;
    if (version == SETTINGS_VERSION_NO_MOUSE && size == (int)sizeof(SettingsNoMouse)) {
        const SettingsNoMouse *old = (const SettingsNoMouse *)data;
        for (int i = 0; i < VOLUME_COUNT; i++) {
            v6->volumes[i] = old->volume;
        }
        v6->fullscreen = old->fullscreen;
        v6->show_fps = old->show_fps;
        memcpy(v6->keys, old->keys, sizeof(v6->keys));
    } else if (version == SETTINGS_VERSION_ONE_VOLUME && size == (int)sizeof(SettingsOneVolume)) {
        const SettingsOneVolume *old = (const SettingsOneVolume *)data;
        for (int i = 0; i < VOLUME_COUNT; i++) {
            v6->volumes[i] = old->volume;
        }
        v6->fullscreen = old->fullscreen;
        v6->show_fps = old->show_fps;
        memcpy(v6->keys, old->keys, sizeof(v6->keys));
        v6->mouse = old->mouse;
    } else if (version == SETTINGS_VERSION_NO_LANGUAGE && size == (int)sizeof(SettingsNoLanguage)) {
        memcpy(v6, data, sizeof(SettingsNoLanguage)); /* prefix of the v6 layout */
    } else if (version == SETTINGS_VERSION_NO_SHAKE && size == (int)sizeof(SettingsNoShake)) {
        memcpy(v6, data, sizeof(SettingsNoShake));
    } else if (version == SETTINGS_VERSION_NO_VIEW_KEY && size == (int)sizeof(SettingsNoViewKey)) {
        memcpy(v6, data, sizeof(SettingsNoViewKey));
    } else {
        return false;
    }
    v6->version = SETTINGS_VERSION_NO_VIEW_KEY;
    return true;
}

static Settings from_v6(const SettingsNoViewKey *old)
{
    Settings s = _settings;

    memcpy(s.volumes, old->volumes, sizeof(s.volumes));
    s.fullscreen = old->fullscreen;
    s.show_fps = old->show_fps;
    memcpy(s.keys, DEFAULT_KEYS, sizeof(s.keys));
    memcpy(s.keys, old->keys, sizeof(old->keys));
    s.mouse = old->mouse;
    s.language = old->language;
    s.camera_shake = old->camera_shake;
    return s;
}

void settings_load(void)
{
    int size = 0;
    unsigned char *data = !_ephemeral && FileExists(SETTINGS_PATH) ? LoadFileData(SETTINGS_PATH, &size) : NULL;
    SettingsNoViewKey v6;

    reset_defaults();
    if (data != NULL && size == (int)sizeof(Settings) && is_valid((const Settings *)data)) {
        memcpy(&_settings, data, sizeof(Settings));
    } else if (data != NULL && read_legacy(data, size, &v6)) {
        Settings migrated = from_v6(&v6);
        if (is_valid(&migrated)) {
            _settings = migrated;
        }
    } else if (data != NULL) {
        TraceLog(LOG_WARNING, "SETTINGS: %s is invalid, using defaults", SETTINGS_PATH);
    }
    UnloadFileData(data);
    if (_settings.fullscreen != IsWindowFullscreen()) {
        ToggleFullscreen();
    }
}

void settings_set_ephemeral(bool on)
{
    _ephemeral = on;
}

bool settings_is_ephemeral(void)
{
    return _ephemeral;
}

void settings_save(void)
{
    if (_ephemeral) {
        return;
    }
    if (!SaveFileData(SETTINGS_PATH, &_settings, sizeof(Settings))) {
        TraceLog(LOG_WARNING, "SETTINGS: could not save %s", SETTINGS_PATH);
    }
}

int settings_key(Action action)
{
    return _settings.keys[action];
}

void settings_set_key(Action action, int key)
{
    for (int i = 0; i < ACTION_COUNT; i++) {
        if (i != (int)action && _settings.keys[i] == key) {
            _settings.keys[i] = _settings.keys[action];
        }
    }
    _settings.keys[action] = key;
}

void settings_reset_keys(void)
{
    memcpy(_settings.keys, DEFAULT_KEYS, sizeof(_settings.keys));
}

float settings_volume(VolumeKind kind)
{
    return _settings.volumes[kind];
}

void settings_change_volume(VolumeKind kind, float delta)
{
    float volume = _settings.volumes[kind] + delta;
    _settings.volumes[kind] = volume < 0.0f ? 0.0f : (volume > 1.0f ? 1.0f : volume);
}

void settings_toggle_fullscreen(void)
{
    ToggleFullscreen();
    _settings.fullscreen = IsWindowFullscreen();
}

bool settings_show_fps(void)
{
    return _settings.show_fps;
}

void settings_toggle_show_fps(void)
{
    _settings.show_fps = !_settings.show_fps;
}

bool settings_mouse_enabled(void)
{
    return _settings.mouse;
}

void settings_toggle_mouse(void)
{
    _settings.mouse = !_settings.mouse;
}

bool settings_camera_shake(void)
{
    return _settings.camera_shake;
}

void settings_toggle_camera_shake(void)
{
    _settings.camera_shake = !_settings.camera_shake;
}

const char *settings_action_name(Action action)
{
    return tr(ACTION_NAMES[action]);
}

const char *settings_key_name(int key)
{
    const char *printable = glfwGetKeyName(key, 0);

    if (printable != NULL && printable[0] != '\0') {
        unsigned char first = (unsigned char)printable[0];
        return (first < 128) ? TextFormat("%c", toupper(first)) : printable;
    }
    switch (key) {
    case KEY_SPACE: return tr(TXT_KEY_SPACE);
    case KEY_ENTER: return tr(TXT_KEY_ENTER);
    case KEY_TAB: return tr(TXT_KEY_TAB);
    case KEY_BACKSPACE: return tr(TXT_KEY_BACKSPACE);
    case KEY_UP: return tr(TXT_KEY_UP);
    case KEY_DOWN: return tr(TXT_KEY_DOWN);
    case KEY_LEFT: return tr(TXT_KEY_LEFT);
    case KEY_RIGHT: return tr(TXT_KEY_RIGHT);
    case KEY_LEFT_SHIFT: return tr(TXT_KEY_LEFT_SHIFT);
    case KEY_RIGHT_SHIFT: return tr(TXT_KEY_RIGHT_SHIFT);
    case KEY_LEFT_CONTROL: return tr(TXT_KEY_LEFT_CONTROL);
    case KEY_RIGHT_CONTROL: return tr(TXT_KEY_RIGHT_CONTROL);
    }
    return TextFormat(tr(TXT_KEY_NUMBER), key);
}

Language settings_language(void)
{
    return (Language)_settings.language;
}

void settings_toggle_language(void)
{
    _settings.language = (_settings.language + 1) % LANG_COUNT;
}
