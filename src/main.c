#include <stdlib.h>
#include <string.h>
#include "raylib.h"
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

int main(int argc, char **argv)
{
    static Game game;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Diorama");
    SetWindowMinSize(WINDOW_MIN_WIDTH, WINDOW_MIN_HEIGHT);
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
    if (argc == 4 && strcmp(argv[1], "--level") == 0
        && !game_start_level(&game, atoi(argv[2]) - 1, atoi(argv[3]) - 1)) {
        TraceLog(LOG_WARNING, "MAIN: level %s-%s not found", argv[2], argv[3]);
    }
    while (!WindowShouldClose() && !game.quit) {
        game_update(&game);
        game_draw(&game);
    }
    game_unload(&game);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
