#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raylib.h"
#include "core/script.h"
#include "core/settings.h"
#include "game/game.h"

static const int WINDOW_WIDTH = 1280;
static const int WINDOW_HEIGHT = 720;
static const int TARGET_FPS = 60;
static const int WINDOW_MIN_WIDTH = 800;
static const int WINDOW_MIN_HEIGHT = 450;
static const char *ICON_PATH = "assets/logo/icon.png";

static void set_window_icon(void)
{
    Image icon = LoadImage(ICON_PATH);

    if (IsImageValid(icon)) {
        SetWindowIcon(icon);
        UnloadImage(icon);
    }
}

typedef struct {
    bool hidden;
    int width, height;
    const char *script;
    const char *out_dir;
    int level_world, level_index;
    int map_world;
    const char *fps_log;
    const char *file;
} Options;

static Options parse_options(int argc, char **argv)
{
    Options o = {false, WINDOW_WIDTH, WINDOW_HEIGHT, NULL, "tools/out", 0, 0, 0, NULL, NULL};

    for (int i = 1; i < argc; i++) {
        bool more = i + 1 < argc;
        if (strcmp(argv[i], "--hidden") == 0) {
            o.hidden = true;
        } else if (strcmp(argv[i], "--size") == 0 && more) {
            if (sscanf(argv[++i], "%dx%d", &o.width, &o.height) != 2 || o.width < 1 || o.height < 1) {
                o.width = WINDOW_WIDTH;
                o.height = WINDOW_HEIGHT;
            }
        } else if (strcmp(argv[i], "--script") == 0 && more) {
            o.script = argv[++i];
        } else if (strcmp(argv[i], "--out") == 0 && more) {
            o.out_dir = argv[++i];
        } else if (strcmp(argv[i], "--level") == 0 && i + 2 < argc) {
            o.level_world = atoi(argv[i + 1]);
            o.level_index = atoi(argv[i + 2]);
            i += 2;
        } else if (strcmp(argv[i], "--map") == 0 && more) {
            o.map_world = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--file") == 0 && more) {
            o.file = argv[++i];
        } else if (strcmp(argv[i], "--fps-log") == 0 && more) {
            o.fps_log = argv[++i];
        }
    }
    return o;
}

int main(int argc, char **argv)
{
    static Game game;
    Options opt = parse_options(argc, argv);

    if (opt.script != NULL) {
        settings_set_ephemeral(true);
        if (!script_load(opt.script, opt.out_dir)) {
            return 2;
        }
    }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | (opt.hidden ? FLAG_WINDOW_HIDDEN : FLAG_VSYNC_HINT));
    InitWindow(opt.width, opt.height, "Diorama");
    SetWindowMinSize(opt.hidden ? 1 : WINDOW_MIN_WIDTH, opt.hidden ? 1 : WINDOW_MIN_HEIGHT);
    set_window_icon();
    SetTargetFPS(TARGET_FPS);
    SetExitKey(KEY_NULL);
    InitAudioDevice();
    settings_load();
    if (!game_init(&game)) {
        CloseAudioDevice();
        CloseWindow();
        return 1;
    }
    if (opt.level_world > 0 && !game_start_level(&game, opt.level_world - 1, opt.level_index - 1)) {
        TraceLog(LOG_WARNING, "MAIN: level %d-%d not found", opt.level_world, opt.level_index);
    }
    if (opt.file != NULL && !game_start_file(&game, opt.file)) {
        TraceLog(LOG_WARNING, "MAIN: level file %s not loadable", opt.file);
    }
    if (opt.map_world > 0 && !game_start_map(&game, opt.map_world - 1)) {
        TraceLog(LOG_WARNING, "MAIN: map %d not found", opt.map_world);
    }
    FILE *fps_log = NULL;
    if (opt.fps_log != NULL) {
        fps_log = fopen(opt.fps_log, "a");
    }
    double fps_next = GetTime() + 1.0;
    while (!WindowShouldClose() && !game.quit && !script_finished()) {
        script_update();
        game_update(&game);
        game_draw(&game);
        if (fps_log && GetTime() >= fps_next) {
            fprintf(fps_log, "%d\n", GetFPS());
            fflush(fps_log);
            fps_next += 1.0;
        }
    }
    if (fps_log) {
        fclose(fps_log);
    }
    game_unload(&game);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
