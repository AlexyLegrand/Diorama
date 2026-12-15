#define _POSIX_C_SOURCE 200809L
#include "core/script.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "raylib.h"
#include "rlgl.h"

/* raylib's AutomationEventType values (private to rcore.c) */
#define AUTOMATION_KEY_UP 1
#define AUTOMATION_KEY_DOWN 2

#define STEP_MAX 256
#define KEYS_PER_STEP 4
#define NAME_MAX_LEN 64
#define PATH_MAX_LEN 1024
#define TARGET_FPS 60
#define HOLD_MAX_DT (1.0f / 30.0f) /* same clamp as MAX_DT in entities/player.c */

typedef enum { STEP_KEY, STEP_HOLD, STEP_WAIT, STEP_SHOT, STEP_BURST, STEP_PERF, STEP_QUIT } StepKind;

typedef struct {
    StepKind kind;
    int keys[KEYS_PER_STEP];
    int key_count;
    float seconds;
    int count;
    char name[NAME_MAX_LEN];
} Step;

typedef struct {
    const char *name;
    int code;
} KeyName;

static const KeyName NAMED_KEYS[] = {
    {"Return", KEY_ENTER}, {"Escape", KEY_ESCAPE}, {"space", KEY_SPACE}, {"Tab", KEY_TAB},
    {"BackSpace", KEY_BACKSPACE}, {"Left", KEY_LEFT}, {"Right", KEY_RIGHT}, {"Up", KEY_UP},
    {"Down", KEY_DOWN}, {"F1", KEY_F1}, {"F2", KEY_F2}, {"F3", KEY_F3}, {"F4", KEY_F4},
    {"F5", KEY_F5}, {"F6", KEY_F6}, {"F7", KEY_F7}, {"F8", KEY_F8}, {"F9", KEY_F9},
    {"F10", KEY_F10}, {"F11", KEY_F11}, {"F12", KEY_F12}, {"Shift", KEY_LEFT_SHIFT},
};

static Step _steps[STEP_MAX];
static int _step_count;
static int _current;
static bool _loaded;
static bool _started;
static float _elapsed;
static int _burst_done;
static char _out_dir[PATH_MAX_LEN / 2];

static bool _shot_requested;
static char _shot_path[PATH_MAX_LEN];

static int _perf_frames;
static double _perf_sum;
static double _perf_max;
static float *_perf_samples;
static int _perf_capacity;

static int key_code(const char *name)
{
    if (strlen(name) == 1) {
        char c = name[0];
        if (c >= 'a' && c <= 'z') {
            return KEY_A + (c - 'a');
        }
        if (c >= 'A' && c <= 'Z') {
            return KEY_A + (c - 'A');
        }
        if (c >= '0' && c <= '9') {
            return KEY_ZERO + (c - '0');
        }
    }
    for (size_t i = 0; i < sizeof(NAMED_KEYS) / sizeof(NAMED_KEYS[0]); i++) {
        if (strcmp(NAMED_KEYS[i].name, name) == 0) {
            return NAMED_KEYS[i].code;
        }
    }
    return -1;
}

static bool parse_keys(Step *s, char *list)
{
    char *save = NULL;

    for (char *tok = strtok_r(list, "+", &save); tok != NULL; tok = strtok_r(NULL, "+", &save)) {
        int code = key_code(tok);
        if (code < 0 || s->key_count >= KEYS_PER_STEP) {
            TraceLog(LOG_ERROR, "SCRIPT: bad key '%s'", tok);
            return false;
        }
        s->keys[s->key_count++] = code;
    }
    return s->key_count > 0;
}

static bool parse_line(char *line, Step *s)
{
    char verb[NAME_MAX_LEN] = "", a[NAME_MAX_LEN] = "", b[NAME_MAX_LEN] = "", c[NAME_MAX_LEN] = "";
    int n = sscanf(line, "%63s %63s %63s %63s", verb, a, b, c);

    if (strcmp(verb, "key") == 0 && n >= 2) {
        s->kind = STEP_KEY;
        return parse_keys(s, a);
    }
    if (strcmp(verb, "hold") == 0 && n >= 3) {
        s->kind = STEP_HOLD;
        s->seconds = (float)atof(b);
        return parse_keys(s, a);
    }
    if (strcmp(verb, "wait") == 0 && n >= 2) {
        s->kind = STEP_WAIT;
        s->seconds = (float)atof(a);
        return true;
    }
    if (strcmp(verb, "shot") == 0 && n >= 2) {
        s->kind = STEP_SHOT;
        strcpy(s->name, a);
        return true;
    }
    if (strcmp(verb, "burst") == 0 && n >= 4) {
        s->kind = STEP_BURST;
        strcpy(s->name, a);
        s->count = atoi(b);
        s->seconds = (float)atof(c);
        return s->count > 0;
    }
    if (strcmp(verb, "perf") == 0 && n >= 2) {
        s->kind = STEP_PERF;
        s->seconds = (float)atof(a);
        return true;
    }
    if (strcmp(verb, "quit") == 0) {
        s->kind = STEP_QUIT;
        return true;
    }
    TraceLog(LOG_ERROR, "SCRIPT: unknown step '%s'", line);
    return false;
}

bool script_load(const char *path, const char *out_dir)
{
    char *text = LoadFileText(path);

    if (text == NULL) {
        TraceLog(LOG_ERROR, "SCRIPT: cannot read %s", path);
        return false;
    }
    snprintf(_out_dir, sizeof(_out_dir), "%s", out_dir);
    MakeDirectory(_out_dir);
    bool ok = true;
    for (char *line = strtok(text, "\r\n"); line != NULL && ok; line = strtok(NULL, "\r\n")) {
        if (line[strspn(line, " \t")] == '\0' || line[strspn(line, " \t")] == '#') {
            continue;
        }
        ok = _step_count < STEP_MAX && parse_line(line, &_steps[_step_count]);
        _step_count++;
    }
    UnloadFileText(text);
    _loaded = ok;
    return ok;
}

bool script_active(void)
{
    return _loaded;
}

bool script_finished(void)
{
    return _loaded && _current >= _step_count;
}

static void send_keys(const Step *s, int type)
{
    for (int i = 0; i < s->key_count; i++) {
        AutomationEvent e = {0};
        e.type = (unsigned int)type;
        e.params[0] = s->keys[i];
        PlayAutomationEvent(e);
    }
}

static void next_step(void)
{
    _current++;
    _started = false;
    _elapsed = 0.0f;
    _burst_done = 0;
}

static int compare_floats(const void *a, const void *b)
{
    float x = *(const float *)a, y = *(const float *)b;
    return (x > y) - (x < y);
}

static void perf_finish(void)
{
    qsort(_perf_samples, (size_t)_perf_frames, sizeof(float), compare_floats);
    double p95 = _perf_frames > 0 ? _perf_samples[(int)((_perf_frames - 1) * 0.95)] : 0.0;
    printf("perf: frames %d avg %.2f ms p95 %.2f ms max %.2f ms\n", _perf_frames,
           _perf_frames > 0 ? _perf_sum / _perf_frames * 1000.0 : 0.0, p95 * 1000.0, _perf_max * 1000.0);
    fflush(stdout);
    free(_perf_samples);
    _perf_samples = NULL;
    SetTargetFPS(TARGET_FPS);
}

static void request_shot(const char *name, int index)
{
    if (index >= 0) {
        snprintf(_shot_path, sizeof(_shot_path), "%s/%s_%02d.png", _out_dir, name, index);
    } else {
        snprintf(_shot_path, sizeof(_shot_path), "%s/%s.png", _out_dir, name);
    }
    _shot_requested = true;
}

void script_update(void)
{
    if (!_loaded || script_finished() || _shot_requested) {
        return;
    }
    Step *s = &_steps[_current];
    float dt = GetFrameTime();

    switch (s->kind) {
    case STEP_KEY:
        if (!_started) {
            send_keys(s, AUTOMATION_KEY_DOWN);
            _started = true;
        } else {
            send_keys(s, AUTOMATION_KEY_UP);
            next_step();
        }
        break;
    case STEP_HOLD:
        if (!_started) {
            send_keys(s, AUTOMATION_KEY_DOWN);
            _started = true;
            break; /* key goes down now: never release it in the same frame, whatever the frame time */
        }
        _elapsed += fminf(dt, HOLD_MAX_DT); /* game time: the player clamps its dt the same way after a capture stall */
        if (_elapsed >= s->seconds) {
            send_keys(s, AUTOMATION_KEY_UP);
            next_step();
        }
        break;
    case STEP_WAIT:
        _elapsed += dt;
        if (_elapsed >= s->seconds) {
            next_step();
        }
        break;
    case STEP_SHOT:
        request_shot(s->name, -1);
        break;
    case STEP_BURST:
        if (_burst_done >= s->count) {
            next_step();
        } else if (_elapsed <= 0.0f) {
            request_shot(s->name, _burst_done);
        } else {
            _elapsed -= dt;
        }
        break;
    case STEP_PERF:
        if (!_started) {
            SetTargetFPS(0);
            _perf_capacity = 1 << 16;
            _perf_samples = malloc(sizeof(float) * (size_t)_perf_capacity);
            _perf_frames = 0;
            _perf_sum = 0.0;
            _perf_max = 0.0;
            _started = true;
            break; /* first frame after the switch is not measured */
        }
        if (_perf_samples != NULL && _perf_frames < _perf_capacity) {
            _perf_samples[_perf_frames++] = dt;
            _perf_sum += dt;
            _perf_max = dt > _perf_max ? dt : _perf_max;
        }
        _elapsed += dt;
        if (_elapsed >= s->seconds) {
            perf_finish();
            next_step();
        }
        break;
    case STEP_QUIT:
        _current = _step_count;
        break;
    }
}

void script_capture(void)
{
    if (!_shot_requested) {
        return;
    }
    rlDrawRenderBatchActive(); /* LoadImageFromScreen does not flush the pending 2D batch (HUD) */
    Image image = LoadImageFromScreen();

    if (ExportImage(image, _shot_path)) {
        printf("saved %s\n", _shot_path);
        fflush(stdout);
    } else {
        TraceLog(LOG_ERROR, "SCRIPT: could not save %s", _shot_path);
    }
    UnloadImage(image);
    _shot_requested = false;
    if (_steps[_current].kind == STEP_SHOT) {
        next_step();
    } else {
        _burst_done++;
        _elapsed = _steps[_current].seconds;
    }
}
