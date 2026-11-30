#ifndef EDITOR_H
#define EDITOR_H

#include <stdbool.h>
#include "raylib.h"
#include "world/level.h"

#define EDITOR_PATH_MAX 96

typedef struct {
    char grid[LEVEL_MAX_HEIGHT][LEVEL_MAX_DEPTH][LEVEL_MAX_WIDTH];
    int width;
    int height;
    int depth;
    GridPos cursor;
    int tile;
    char path[EDITOR_PATH_MAX];
    const char *message;
    double message_time;
} Editor;

bool editor_open(Editor *editor, const char *path);

bool editor_update(Editor *editor, Level *level, float camera_yaw);

Vector3 editor_cursor_position(const Editor *editor);

void editor_draw_cursor(const Editor *editor);

void editor_draw_hud(const Editor *editor);

#endif
