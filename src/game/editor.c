#include <stdio.h>
#include <string.h>
#include "game/editor.h"
#include "world/movement.h"
#include "core/settings.h"
#include "ui/ui.h"

#define TEXT_MAX ((LEVEL_MAX_WIDTH + 1) * LEVEL_MAX_DEPTH * LEVEL_MAX_HEIGHT + LEVEL_MAX_HEIGHT + 1)

typedef struct {
    char symbol;
    const char *name;
    const char *variants;
} Tile;

static const Tile TILES[] = {
    { '#', "Ground", NULL },
    { 'S', "Stone", NULL },
    { 'W', "Wood", NULL },
    { 'K', "Brick", NULL },
    { 'c', "Crate", NULL },
    { '^', "Stairs", "^>v<" },
    { 'n', "Ladder", "nesw" },
    { 'k', "Crank", NULL },
    { 'i', "Ice", NULL },
    { 'p', "Platform", NULL },
    { '*', "Golden seed", NULL },
    { 'o', "Lotus", NULL },
    { '@', "Start", NULL },
    { 'T', "Round tree", NULL },
    { 'P', "Pine tree", NULL },
    { 'B', "Bush", NULL },
    { 'F', "Fern", NULL },
    { 'g', "Grass", NULL },
    { 'f', "Flowers", NULL },
    { 'm', "Mushrooms", NULL },
    { 'I', "Ground with ivy", NULL },
    { 'V', "Ground with vines", NULL },
    { '_', "Plate", NULL },
    { 'R', "Toggle block (up)", "RL" },
    { 'X', "Burr", "XZ" },
    { '$', "Petal", NULL },
    { '=', "Fence", NULL },
    { '!', "Sign", NULL },
    { 'H', "Pillar", NULL },
    { '1', "Level entrance", "123456789" },
    { '+', "Portal to next world", NULL },
    { '-', "Portal to previous world", NULL },
};
#define TILE_COUNT ((int)(sizeof(TILES) / sizeof(TILES[0])))

static const char EMPTY = '.';
static const double MESSAGE_DURATION = 2.5;
static const int HUD_SIZE = 22;
static const int HUD_MARGIN = 20;
static const int HUD_LINE = 28;
static const Color CURSOR_COLOR = { 255, 210, 60, 255 };
static const float CURSOR_ALPHA = 0.18f;
static const float CURSOR_SIZE = 1.04f;

static char current_symbol(const Editor *editor)
{
    return TILES[editor->tile].symbol;
}

static void show(Editor *editor, const char *message)
{
    editor->message = message;
    editor->message_time = GetTime();
}

static int build_text(const Editor *editor, char *out)
{
    int n = 0;

    for (int y = 0; y < editor->height; y++) {
        if (y > 0) {
            out[n++] = '\n';
        }
        for (int z = 0; z < editor->depth; z++) {
            memcpy(out + n, editor->grid[y][z], (size_t)editor->width);
            n += editor->width;
            out[n++] = '\n';
        }
    }
    out[n] = '\0';
    return n;
}

static bool rebuild(Editor *editor, Level *level)
{
    char text[TEXT_MAX];
    Level parsed;

    build_text(editor, text);
    if (!level_parse(&parsed, text, editor->path)) {
        show(editor, "Invalid level: it needs exactly one start '@'");
        return false;
    }
    *level = parsed;
    return true;
}

bool editor_open(Editor *editor, const char *path)
{
    char *text = LoadFileText(path);
    int y = 0;
    int z = 0;

    if (text == NULL) {
        return false;
    }
    memset(editor->grid, EMPTY, sizeof(editor->grid));
    editor->width = 0;
    editor->depth = 0;
    for (char *line = text; line != NULL; ) {
        char *end = strchr(line, '\n');
        int length = end != NULL ? (int)(end - line) : (int)strlen(line);
        if (length > 0 && line[length - 1] == '\r') {
            length--;
        }
        if (length == 0 && z > 0) {
            editor->depth = z;
            y++;
            z = 0;
        } else if (length > 0 && y < LEVEL_MAX_HEIGHT && z < LEVEL_MAX_DEPTH) {
            editor->width = length < LEVEL_MAX_WIDTH ? length : LEVEL_MAX_WIDTH;
            memcpy(editor->grid[y][z], line, (size_t)editor->width);
            z++;
        }
        line = end != NULL ? end + 1 : NULL;
    }
    UnloadFileText(text);
    if (z > 0) {
        editor->depth = z;
        y++;
    }
    editor->height = y;
    snprintf(editor->path, sizeof(editor->path), "%s", path);
    editor->cursor = (GridPos){ editor->width / 2, editor->height > 1 ? 1 : 0, editor->depth / 2 };
    editor->tile = 0;
    show(editor, "Editor opened");
    return editor->width > 0 && editor->height > 0;
}

static void clear_symbol(Editor *editor, char symbol)
{
    for (int y = 0; y < editor->height; y++) {
        for (int z = 0; z < editor->depth; z++) {
            for (int x = 0; x < editor->width; x++) {
                if (editor->grid[y][z][x] == symbol) {
                    editor->grid[y][z][x] = EMPTY;
                }
            }
        }
    }
}

static bool unique_symbol(char symbol)
{
    return symbol == '@' || symbol == '+' || symbol == '-' || (symbol >= '1' && symbol <= '9');
}

static void place(Editor *editor, char symbol)
{
    if (unique_symbol(symbol)) {
        clear_symbol(editor, symbol);
    }
    editor->grid[editor->cursor.y][editor->cursor.z][editor->cursor.x] = symbol;
}

static void rotate_tile(Editor *editor)
{
    const Tile *tile = &TILES[editor->tile];
    char *cell = &editor->grid[editor->cursor.y][editor->cursor.z][editor->cursor.x];

    if (tile->variants == NULL) {
        return;
    }
    const char *at = strchr(tile->variants, *cell);
    if (at == NULL) {
        return;
    }
    int count = (int)strlen(tile->variants);
    *cell = tile->variants[((at - tile->variants) + 1) % count];
}

static void resize(Editor *editor, int dx, int dy, int dz)
{
    int width = editor->width + dx;
    int height = editor->height + dy;
    int depth = editor->depth + dz;

    if (width < 1 || width > LEVEL_MAX_WIDTH || height < 1 || height > LEVEL_MAX_HEIGHT
        || depth < 1 || depth > LEVEL_MAX_DEPTH) {
        show(editor, "Size limit reached");
        return;
    }
    for (int y = 0; y < LEVEL_MAX_HEIGHT; y++) {
        for (int z = 0; z < LEVEL_MAX_DEPTH; z++) {
            for (int x = 0; x < LEVEL_MAX_WIDTH; x++) {
                if (x >= width || y >= height || z >= depth) {
                    editor->grid[y][z][x] = EMPTY;
                }
            }
        }
    }
    editor->width = width;
    editor->height = height;
    editor->depth = depth;
    editor->cursor.x = editor->cursor.x < width ? editor->cursor.x : width - 1;
    editor->cursor.y = editor->cursor.y < height ? editor->cursor.y : height - 1;
    editor->cursor.z = editor->cursor.z < depth ? editor->cursor.z : depth - 1;
}

static void save(Editor *editor)
{
    char text[TEXT_MAX];

    build_text(editor, text);
    show(editor, SaveFileText(editor->path, text) ? "Saved" : "Save failed");
}

static void move_cursor(Editor *editor, float camera_yaw)
{
    static const int DX[4] = { [DIR_NORTH] = 0, [DIR_EAST] = 1, [DIR_SOUTH] = 0, [DIR_WEST] = -1 };
    static const int DZ[4] = { [DIR_NORTH] = -1, [DIR_EAST] = 0, [DIR_SOUTH] = 1, [DIR_WEST] = 0 };
    int input_x = 0;
    int input_y = 0;

    if (IsKeyPressed(settings_key(ACTION_UP)) || IsKeyPressedRepeat(settings_key(ACTION_UP))) {
        input_y = 1;
    } else if (IsKeyPressed(settings_key(ACTION_DOWN)) || IsKeyPressedRepeat(settings_key(ACTION_DOWN))) {
        input_y = -1;
    } else if (IsKeyPressed(settings_key(ACTION_RIGHT)) || IsKeyPressedRepeat(settings_key(ACTION_RIGHT))) {
        input_x = 1;
    } else if (IsKeyPressed(settings_key(ACTION_LEFT)) || IsKeyPressedRepeat(settings_key(ACTION_LEFT))) {
        input_x = -1;
    }
    if (input_x != 0 || input_y != 0) {
        Direction dir = movement_input_direction(camera_yaw, input_x, input_y);
        int x = editor->cursor.x + DX[dir];
        int z = editor->cursor.z + DZ[dir];
        editor->cursor.x = x < 0 ? 0 : (x >= editor->width ? editor->width - 1 : x);
        editor->cursor.z = z < 0 ? 0 : (z >= editor->depth ? editor->depth - 1 : z);
    }
    if (IsKeyPressed(KEY_PAGE_UP) && editor->cursor.y < editor->height - 1) {
        editor->cursor.y++;
    }
    if (IsKeyPressed(KEY_PAGE_DOWN) && editor->cursor.y > 0) {
        editor->cursor.y--;
    }
}

static void pick_tile(Editor *editor)
{
    bool back = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);

    if (IsKeyPressed(KEY_TAB)) {
        editor->tile = (editor->tile + (back ? TILE_COUNT - 1 : 1)) % TILE_COUNT;
    }
}

static bool edit_level(Editor *editor)
{
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
        place(editor, current_symbol(editor));
    } else if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_DELETE)) {
        place(editor, EMPTY);
    } else if (IsKeyPressed(KEY_R) && !ctrl) {
        rotate_tile(editor);
    } else if (IsKeyPressed(KEY_F5) || IsKeyPressed(KEY_F6)) {
        resize(editor, IsKeyPressed(KEY_F6) ? 1 : -1, 0, 0);
    } else if (IsKeyPressed(KEY_F7) || IsKeyPressed(KEY_F8)) {
        resize(editor, 0, 0, IsKeyPressed(KEY_F8) ? 1 : -1);
    } else if (IsKeyPressed(KEY_F9) || IsKeyPressed(KEY_F10)) {
        resize(editor, 0, IsKeyPressed(KEY_F10) ? 1 : -1, 0);
    } else {
        return false;
    }
    return true;
}

bool editor_update(Editor *editor, Level *level, float camera_yaw)
{
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    if (IsKeyPressed(KEY_F2) || IsKeyPressed(KEY_ESCAPE)) {
        return true;
    }
    if (ctrl && IsKeyPressed(KEY_S)) {
        save(editor);
        return false;
    }
    move_cursor(editor, camera_yaw);
    pick_tile(editor);
    if (edit_level(editor)) {
        rebuild(editor, level);
    }
    return false;
}

Vector3 editor_cursor_position(const Editor *editor)
{
    return (Vector3){ (float)editor->cursor.x, (float)editor->cursor.y, (float)editor->cursor.z };
}

void editor_draw_cursor(const Editor *editor)
{
    Vector3 center = editor_cursor_position(editor);

    DrawCube(center, CURSOR_SIZE, CURSOR_SIZE, CURSOR_SIZE, Fade(CURSOR_COLOR, CURSOR_ALPHA));
    DrawCubeWires(center, CURSOR_SIZE, CURSOR_SIZE, CURSOR_SIZE, CURSOR_COLOR);
}

static void hud_line(int line, const char *text, Color color)
{
    int y = ui_px(HUD_MARGIN) + line * ui_px(HUD_LINE);

    DrawRectangle(ui_px(HUD_MARGIN) - 6, y - 3, ui_measure(text, ui_px(HUD_SIZE)) + 12, ui_px(HUD_LINE) - 2,
                  Fade(BLACK, 0.55f));
    ui_text(text, ui_px(HUD_MARGIN), y, ui_px(HUD_SIZE), color);
}

void editor_draw_hud(const Editor *editor)
{
    const Tile *tile = &TILES[editor->tile];
    char under = editor->grid[editor->cursor.y][editor->cursor.z][editor->cursor.x];

    hud_line(0, TextFormat("LEVEL EDITOR  -  %s", editor->path), CURSOR_COLOR);
    hud_line(1, TextFormat("Tile: '%c' %s   (Tab / Shift+Tab)", tile->symbol, tile->name), WHITE);
    hud_line(2, TextFormat("Cursor: %d, %d, %d  on '%c'   Size: %d x %d x %d", editor->cursor.x, editor->cursor.y,
                           editor->cursor.z, under, editor->width, editor->height, editor->depth), WHITE);
    hud_line(3, "Move: walk keys   Floor: PageUp / PageDown   Camera: arrows", LIGHTGRAY);
    hud_line(4, "Place: Space   Erase: Backspace   Rotate / number: R", LIGHTGRAY);
    hud_line(5, "Size: F5 F6 width   F7 F8 depth   F9 F10 height", LIGHTGRAY);
    hud_line(6, "Save: Ctrl+S   Play: F2 or Escape", LIGHTGRAY);
    if (editor->message != NULL && GetTime() - editor->message_time < MESSAGE_DURATION) {
        hud_line(8, editor->message, CURSOR_COLOR);
    }
}
