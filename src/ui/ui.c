#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raylib.h"
#include "rlgl.h"
#include "ui/ui.h"
#include "core/settings.h"
#include "core/sfx.h"
#include "core/i18n.h"
#include "render/crystal_hue.h"

static const int UI_REFERENCE_WIDTH = 1280;
static const int UI_REFERENCE_HEIGHT = 720;
static const int TITLE_SIZE = 80;
static const int TITLE_Y = 80;
static const int ITEM_SIZE = 36;
static const int ITEM_SPACING = 60;
static const int COMPACT_THRESHOLD = 5;
static const int COMPACT_ITEM_SIZE = 26;
static const int COMPACT_ITEM_SPACING = 44;
static const int COMPACT_PANEL_WIDTH = 460;
static const int PANEL_WIDTH = 380;
static const int PANEL_PADDING = 24;
static const float PANEL_ROUNDNESS = 0.25f;
static const int PANEL_SEGMENTS = 8;
static const int SHADOW_OFFSET = 3;
#define KEY_NAME_MAX 16
#define HINT_MAX 128

static const int HUD_MARGIN = 20;
static const int HUD_PADDING = 12;

static const float PAD_RADIUS = 0.42f;
static const float PAD_HEIGHT = 0.06f;
static const float PAD_FLOOR_OFFSET = 0.5f;
static const int PAD_SLICES = 20;
static const float LABEL_HEIGHT = 1.4f;
static const int LABEL_SIZE = 30;
static const int PROMPT_SIZE = 28;
static const int PROMPT_BOTTOM = 90;
static const int BOTTOM_MENU_MARGIN = 60;
static const int MENU_GAP = 20;
static const char *PORTRAIT_PATH = "assets/hud/sprout_portrait.png";
static const char *PORTRAIT_IDLE_PATH = "assets/hud/sprout_portrait_idle_sheet.png";
static const char *PORTRAIT_HAPPY_PATH = "assets/hud/sprout_portrait_happy_sheet.png";
static const char *PORTRAIT_HURT_PATH = "assets/hud/sprout_portrait_hurt_sheet.png";
static const char *PORTRAIT_WAVE_PATH = "assets/hud/sprout_portrait_wave_sheet.png";
static const char *PORTRAIT_WORRIED_PATH = "assets/hud/sprout_portrait_worried_sheet.png";
static const float PORTRAIT_SQUASH = 1.12f;
static const float PORTRAIT_SQUASH_TIME = 0.15f;
static const int PORTRAIT_HURT_SHAKE = 3;
static const float PORTRAIT_SHAKE_HZ = 30.0f;
static const char *ICON_FULL_PATH = "assets/hud/crystal_lotus_icon.png";
static const char *ICON_EMPTY_PATH = "assets/hud/crystal_lotus_icon_empty.png";
static const char *SEED_ICON_PATH = "assets/hud/golden_seed_icon.png";
static const char *PETAL_ICON_PATH = "assets/hud/petal_icon.png";
static const char *MEDAL_PATH = "assets/hud/challenge_medal.png";
static const char *MEDAL_EMPTY_PATH = "assets/hud/challenge_medal_empty.png";
static const float MEDAL_LABEL_SHARE = 0.4f;   /* medal dot size against the map label height */
static const int PLATE_MEDAL_SIZE = 56;
static const int PLATE_TEXT_SIZE = 30;
static const int PLATE_PAD = 18;
static const float PLATE_Y_RATIO = 0.32f;
static const float PLATE_POP_TIME = 0.35f;
static const float PLATE_DELAY = 0.9f;
static const int SUMMARY_TEXT_SIZE = 30;
static const int CARD_CHALLENGE_SIZE = 22;
static const float PORTRAIT_FPS = 12.5f;
static const int PORTRAIT_SIZE = 100;
static const int HUD_NUMBER_SIZE = 40;
static const int HUD_NUMBER_OUTLINE = 3;
static const int ICON_SIZE = 50;
static const int ICON_GAP = 4;
static const int MAP_ICON_SIZE = 40;
static const int SEED_ICON_RADIUS = 14;
static const Color HUD_NUMBER_COLOR = { 255, 206, 60, 255 };
static const Color HUD_OUTLINE_COLOR = { 70, 40, 10, 255 };
static const float MENU_APPEAR_TIME = 0.22f;
static const int MENU_APPEAR_OFFSET = 26;
static const float ICON_POP_TIME = 0.35f;
static const float ICON_POP_AMOUNT = 0.6f;
static const int CARD_SIZE = 64;
static const float CARD_HEIGHT = 0.3f;
static const int BOTTOM_ITEM_SIZE = 30;
static const int BOTTOM_CELL_WIDTH = 260;

static const int PILL_WIDTH = 340;
static const int PILL_OUTLINE = 3;
static const int PILL_SHADOW = 4;
static const float PILL_HEIGHT_RATIO = 1.0f;
static const float PILL_SELECTED_SCALE = 1.08f;
static const float PILL_SPRING_OMEGA = 38.0f;
static const float PILL_SPRING_DAMPING = 0.6f;
static const float PILL_MAX_DT = 0.033f;
#define PILL_MAX 16
static const Color PILL_FILL = { 247, 243, 234, 255 };
static const Color PILL_OUTLINE_COLOR = { 58, 42, 32, 255 };
static const Color PILL_TEXT = { 179, 38, 46, 255 };
static const Color PILL_SHADOW_COLOR = { 0, 0, 0, 90 };
static const Color PANEL_COLOR = { 20, 24, 40, 190 };
static const Color SHADOW_COLOR = { 0, 0, 0, 160 };
static const int HINT_KEY_SIZE = 22;
static const int HINT_PAD = 10;
static const int HINT_GAP = 14;
static const int HINT_WORD_GAP = 8;
static const int KEY_CAP_PAD = 7;
static const int KEY_CAP_SHADOW = 2;
static const int KEY_CAP_OUTLINE = 2;
static const Color HINT_STRIP = { 0, 0, 0, 120 };
static const Color KEY_CAP_FILL = { 244, 240, 230, 255 };
static const Color KEY_CAP_EDGE = { 58, 42, 32, 255 };
static const Color KEY_CAP_TEXT = { 58, 42, 32, 255 };
static const Color KEY_CAP_SHADOW_COLOR = { 0, 0, 0, 110 };
static const int LABEL_PAD_X = 14;
static const int LABEL_PAD_Y = 4;
static const int LABEL_OUTLINE = 2;
static const Color LABEL_DONE_FILL = { 255, 214, 90, 255 };
static const Color LABEL_LOCKED_FILL = { 168, 168, 174, 255 };
static const Color LABEL_LOCKED_TEXT = { 96, 96, 104, 255 };
static const int CARD_NAME_SIZE = 64;
static const int CARD_SUB_SIZE = 28;
static const int CARD_PAD_X = 48;
static const int CARD_PAD_Y = 20;
static const int CARD_SUB_GAP = 4;
static const int CARD_OUTLINE = 4;
static const int CARD_TAIL = 60;
static const int CARD_TAIL_OVERLAP = 12;
static const int CARD_RISE = 20;
static const float CARD_TOP_RATIO = 0.22f;
static const float CARD_POP_TIME = 0.3f;
static const float CARD_HOLD_TIME = 1.8f;
static const float CARD_OUT_TIME = 0.4f;
static const float CARD_OUT_BACK = 1.7f;
static const Color CARD_FILL = { 250, 240, 215, 255 };
static const Color CARD_EDGE = { 90, 60, 40, 255 };
static const Color CARD_TAIL_FILL = { 220, 200, 165, 255 };
static const Color CARD_TEXT = { 70, 45, 30, 255 };
static const Color STAMP_GOLD = { 190, 120, 10, 255 };
static const Color PAD_OPEN = { 245, 245, 255, 255 };
static const Color PAD_DONE = { 255, 203, 0, 255 };
static const Color PAD_LOCKED = { 90, 90, 100, 255 };
static const Color PORTAL_OPEN = { 170, 110, 255, 255 };

static const char *FONT_PATH = "assets/fonts/LilitaOne-Regular.ttf";
static const int FONT_BASE_SIZE = 96;
static const float FONT_SPACING_RATIO = 0.04f;
static const int FONT_EXTRA_CODEPOINTS[] = { 0x152, 0x153, 0x2019, 0x2026 };
#define FONT_ASCII_FIRST 32
#define FONT_ASCII_LAST 126
#define FONT_LATIN1_FIRST 160
#define FONT_LATIN1_LAST 255

static Font font;
static Texture2D portrait;
static Texture2D portrait_idle;
static Texture2D portrait_happy;
static Texture2D portrait_hurt;
static Texture2D portrait_wave;
static Texture2D portrait_worried;
static Texture2D icon_full;
static Texture2D icon_empty;
static Texture2D seed_icon;
static Texture2D petal_icon;
static Texture2D medal;
static Texture2D medal_empty;
static const bool *map_medals;
static Image icon_source;
static double shot_start = -1000.0;
static PortraitShot shot_kind = PORTRAIT_WAVE;
static bool portrait_worried_on;

static Texture2D load_hud_texture(const char *path)
{
    Texture2D texture = FileExists(path) ? LoadTexture(path) : (Texture2D){0};

    if (IsTextureValid(texture)) {
        SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    }
    return texture;
}

static void unload_hud_texture(Texture2D *texture)
{
    if (IsTextureValid(*texture)) {
        UnloadTexture(*texture);
    }
    *texture = (Texture2D){0};
}

void ui_load_hud(void)
{
    portrait = load_hud_texture(PORTRAIT_PATH);
    portrait_idle = load_hud_texture(PORTRAIT_IDLE_PATH);
    portrait_happy = load_hud_texture(PORTRAIT_HAPPY_PATH);
    portrait_hurt = load_hud_texture(PORTRAIT_HURT_PATH);
    portrait_wave = load_hud_texture(PORTRAIT_WAVE_PATH);
    portrait_worried = load_hud_texture(PORTRAIT_WORRIED_PATH);
    icon_empty = load_hud_texture(ICON_EMPTY_PATH);
    seed_icon = load_hud_texture(SEED_ICON_PATH);
    petal_icon = load_hud_texture(PETAL_ICON_PATH);
    medal = load_hud_texture(MEDAL_PATH);
    medal_empty = load_hud_texture(MEDAL_EMPTY_PATH);
    icon_source = FileExists(ICON_FULL_PATH) ? LoadImage(ICON_FULL_PATH) : (Image){0};
    if (IsImageValid(icon_source)) {
        ImageFormat(&icon_source, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    }
}

void ui_unload_hud(void)
{
    unload_hud_texture(&portrait);
    unload_hud_texture(&portrait_idle);
    unload_hud_texture(&portrait_happy);
    unload_hud_texture(&portrait_hurt);
    unload_hud_texture(&portrait_wave);
    unload_hud_texture(&portrait_worried);
    unload_hud_texture(&icon_full);
    unload_hud_texture(&icon_empty);
    unload_hud_texture(&seed_icon);
    unload_hud_texture(&petal_icon);
    unload_hud_texture(&medal);
    unload_hud_texture(&medal_empty);
    if (IsImageValid(icon_source)) {
        UnloadImage(icon_source);
    }
}

void ui_set_collectible_hue(float hue)
{
    if (!IsImageValid(icon_source)) {
        return;
    }
    Image tinted = ImageCopy(icon_source);
    Color *pixels = (Color *)tinted.data;
    for (int i = 0; i < tinted.width * tinted.height; i++) {
        if (pixels[i].a > 0 && crystal_hue_matches(pixels[i])) {
            pixels[i] = crystal_hue_shift(pixels[i], hue);
        }
    }
    unload_hud_texture(&icon_full);
    icon_full = LoadTextureFromImage(tinted);
    SetTextureFilter(icon_full, TEXTURE_FILTER_BILINEAR);
    UnloadImage(tinted);
}

static Texture2D shot_sheet(PortraitShot shot)
{
    Texture2D sheets[] = { portrait_happy, portrait_hurt, portrait_wave };

    return IsTextureValid(sheets[shot]) ? sheets[shot] : portrait_idle;
}

static bool shot_playing(PortraitShot shot, double start)
{
    Texture2D sheet = shot_sheet(shot);

    return IsTextureValid(sheet) && (GetTime() - start) * PORTRAIT_FPS < sheet.width / (float)sheet.height;
}

void ui_portrait_play(PortraitShot shot)
{
    /* indexed by PortraitShot: hurt > happy > wave */
    static const int priority[] = { 2, 3, 1 };

    if (shot_playing(shot_kind, shot_start) && priority[shot] < priority[shot_kind]) {
        return;
    }
    shot_kind = shot;
    shot_start = GetTime();
}

void ui_portrait_set_worried(bool worried)
{
    portrait_worried_on = worried;
}

float ui_scale(void)
{
    float by_height = GetScreenHeight() / (float)UI_REFERENCE_HEIGHT;
    float by_width = GetScreenWidth() / (float)UI_REFERENCE_WIDTH;

    return by_height < by_width ? by_height : by_width;
}

int ui_px(int pixels)
{
    return (int)(pixels * ui_scale() + 0.5f);
}
static bool font_loaded;

void ui_load_font(void)
{
    int codepoints[(FONT_ASCII_LAST - FONT_ASCII_FIRST + 1) + (FONT_LATIN1_LAST - FONT_LATIN1_FIRST + 1)
                   + sizeof(FONT_EXTRA_CODEPOINTS) / sizeof(FONT_EXTRA_CODEPOINTS[0])];
    int count = 0;

    for (int c = FONT_ASCII_FIRST; c <= FONT_ASCII_LAST; c++) {
        codepoints[count++] = c;
    }
    for (int c = FONT_LATIN1_FIRST; c <= FONT_LATIN1_LAST; c++) {
        codepoints[count++] = c;
    }
    for (size_t i = 0; i < sizeof(FONT_EXTRA_CODEPOINTS) / sizeof(FONT_EXTRA_CODEPOINTS[0]); i++) {
        codepoints[count++] = FONT_EXTRA_CODEPOINTS[i];
    }
    if (!FileExists(FONT_PATH)) {
        TraceLog(LOG_WARNING, "UI: %s not found, using the default font", FONT_PATH);
        return;
    }
    font = LoadFontEx(FONT_PATH, FONT_BASE_SIZE, codepoints, count);
    font_loaded = IsFontValid(font);
    if (font_loaded) {
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }
}

void ui_unload_font(void)
{
    if (font_loaded) {
        UnloadFont(font);
        font_loaded = false;
    }
}

static Font current_font(void)
{
    return font_loaded ? font : GetFontDefault();
}

static float spacing_for(int size)
{
    return font_loaded ? size * FONT_SPACING_RATIO : size / 10.0f;
}

void ui_text(const char *text, int x, int y, int size, Color color)
{
    DrawTextEx(current_font(), text, (Vector2){ (float)x, (float)y }, (float)size, spacing_for(size), color);
}

int ui_measure(const char *text, int size)
{
    return (int)MeasureTextEx(current_font(), text, (float)size, spacing_for(size)).x;
}

static void draw_text_shadowed(const char *text, int x, int y, int size, Color color)
{
    ui_text(text, x + ui_px(SHADOW_OFFSET), y + ui_px(SHADOW_OFFSET), size, SHADOW_COLOR);
    ui_text(text, x, y, size, color);
}

static void draw_centered_at(const char *text, int center_x, int y, int size, Color color)
{
    draw_text_shadowed(text, center_x - ui_measure(text, size) / 2, y, size, color);
}

static void draw_centered(const char *text, int y, int size, Color color)
{
    draw_centered_at(text, GetScreenWidth() / 2, y, size, color);
}

static void draw_panel(int x, int y, int width, int height)
{
    DrawRectangleRounded((Rectangle){ x, y, width, height }, PANEL_ROUNDNESS, PANEL_SEGMENTS, PANEL_COLOR);
}

typedef struct {
    bool horizontal;
    int item_size;
    int spacing;
    int cell_w;
    int panel_x;
    int panel_y;
    int panel_w;
    int panel_h;
    int top;
} MenuLayout;

static MenuAnchor menu_anchor = MENU_ANCHOR_CENTER;

void ui_set_menu_anchor(MenuAnchor anchor)
{
    menu_anchor = anchor;
}

static Color pill_selected_color = { 96, 168, 84, 255 };

void ui_set_menu_color(Color color)
{
    pill_selected_color = color;
}

bool ui_menu_is_left(void)
{
    return menu_anchor == MENU_ANCHOR_LEFT;
}

bool ui_menu_is_row(void)
{
    return menu_anchor == MENU_ANCHOR_BOTTOM;
}

static int hint_strip_y(void);

static MenuLayout menu_layout(int count)
{
    bool compact = count > COMPACT_THRESHOLD;
    MenuLayout m;

    m.item_size = compact ? ui_px(COMPACT_ITEM_SIZE) : ui_px(ITEM_SIZE);
    m.spacing = compact ? ui_px(COMPACT_ITEM_SPACING) : ui_px(ITEM_SPACING);
    m.panel_w = compact ? ui_px(COMPACT_PANEL_WIDTH) : ui_px(PANEL_WIDTH);
    m.panel_h = count * m.spacing + ui_px(PANEL_PADDING);
    m.panel_x = GetScreenWidth() / 2 - m.panel_w / 2;
    int region_top = ui_px(TITLE_Y) + ui_px(TITLE_SIZE) + ui_px(MENU_GAP);
    int region_bottom = hint_strip_y() - ui_px(MENU_GAP);
    int region_h = region_bottom - region_top;
    if (m.panel_h > region_h && region_h > 0) {
        float shrink = (float)region_h / (float)m.panel_h;
        m.spacing = (int)(m.spacing * shrink);
        m.item_size = (int)(m.item_size * shrink);
        m.panel_h = count * m.spacing + ui_px(PANEL_PADDING);
    }
    m.panel_y = region_top + (region_h - m.panel_h) / 2;
    m.top = m.panel_y + ui_px(PANEL_PADDING);
    m.horizontal = menu_anchor == MENU_ANCHOR_BOTTOM;
    if (menu_anchor == MENU_ANCHOR_LEFT) {
        m.panel_w = ui_px(PILL_WIDTH) + 2 * ui_px(HUD_PADDING);
        m.panel_x = GetScreenWidth() / 6 - m.panel_w / 2;
        if (m.panel_x < ui_px(HUD_MARGIN)) {
            m.panel_x = ui_px(HUD_MARGIN);
        }
        m.panel_y = (GetScreenHeight() - m.panel_h) / 2;
        m.top = m.panel_y + ui_px(PANEL_PADDING);
    }
    m.cell_w = 0;
    if (m.horizontal) {
        m.item_size = ui_px(BOTTOM_ITEM_SIZE);
        m.cell_w = ui_px(BOTTOM_CELL_WIDTH);
        m.panel_w = count * m.cell_w + 2 * ui_px(HUD_PADDING);
        m.panel_h = m.item_size + 2 * ui_px(PANEL_PADDING);
        m.panel_x = GetScreenWidth() / 2 - m.panel_w / 2;
        m.panel_y = GetScreenHeight() - m.panel_h - ui_px(BOTTOM_MENU_MARGIN);
        m.top = m.panel_y + ui_px(PANEL_PADDING);
    }
    return m;
}

static Rectangle item_rect(MenuLayout m, int index)
{
    float pad = (float)ui_px(HUD_PADDING);

    if (m.horizontal) {
        return (Rectangle){ m.panel_x + pad + index * m.cell_w, m.top - pad / 2, (float)m.cell_w, m.item_size + pad };
    }
    return (Rectangle){ m.panel_x + pad, m.top + index * m.spacing - pad / 2, m.panel_w - 2 * pad, m.item_size + pad };
}

int ui_menu_hovered(int count)
{
    if (!settings_mouse_enabled()) {
        return -1;
    }
    MenuLayout m = menu_layout(count);
    Vector2 mouse = GetMousePosition();

    for (int i = 0; i < count; i++) {
        if (CheckCollisionPointRec(mouse, item_rect(m, i))) {
            return i;
        }
    }
    return -1;
}

bool ui_menu_clicked(int count)
{
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && ui_menu_hovered(count) >= 0;
}

static int navigate(int selected, int count)
{
    bool horizontal = menu_anchor == MENU_ANCHOR_BOTTOM;
    bool next = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)
                || (horizontal && (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)));
    bool previous = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)
                    || (horizontal && (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)));

    if (next) {
        return (selected + 1) % count;
    }
    if (previous) {
        return (selected + count - 1) % count;
    }
    Vector2 delta = GetMouseDelta();
    bool mouse_active = delta.x != 0.0f || delta.y != 0.0f || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    int hovered = mouse_active ? ui_menu_hovered(count) : -1;
    return hovered >= 0 ? hovered : selected;
}

int ui_navigate(int selected, int count)
{
    int next = navigate(selected, count);

    if (next != selected) {
        sfx_play(SFX_UI_MOVE);
    }
    return next;
}

bool ui_confirm_pressed(void)
{
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
}

static double menu_open_time = -10.0;

void ui_menu_restart_animation(void)
{
    menu_open_time = GetTime();
}

static float pill_scale[PILL_MAX + 1];
static float pill_velocity[PILL_MAX + 1];

/* Underdamped spring: slight overshoot when a pill grows to its selected size. */
static float pill_step(int index, float target)
{
    float dt = fminf(GetFrameTime(), PILL_MAX_DT);
    float accel = PILL_SPRING_OMEGA * PILL_SPRING_OMEGA * (target - pill_scale[index])
                  - 2.0f * PILL_SPRING_DAMPING * PILL_SPRING_OMEGA * pill_velocity[index];

    pill_velocity[index] += accel * dt;
    pill_scale[index] += pill_velocity[index] * dt;
    return pill_scale[index];
}

static void draw_pill(Rectangle cell, const char *label, int text_size, bool selected, float scale)
{
    float height = cell.height * PILL_HEIGHT_RATIO;
    Rectangle pill = { 0.0f, 0.0f, cell.width * scale, height * scale };
    int outline = ui_px(PILL_OUTLINE);

    pill.x = cell.x + (cell.width - pill.width) / 2;
    pill.y = cell.y + (cell.height - pill.height) / 2;
    DrawRectangleRounded((Rectangle){ pill.x, pill.y + ui_px(PILL_SHADOW), pill.width, pill.height }, 1.0f, PANEL_SEGMENTS * 2, PILL_SHADOW_COLOR);
    DrawRectangleRounded((Rectangle){ pill.x - outline, pill.y - outline, pill.width + 2 * outline, pill.height + 2 * outline },
                         1.0f, PANEL_SEGMENTS * 2, PILL_OUTLINE_COLOR);
    DrawRectangleRounded(pill, 1.0f, PANEL_SEGMENTS * 2, selected ? pill_selected_color : PILL_FILL);
    int size = (int)(text_size * scale);
    ui_text(label, (int)(pill.x + (pill.width - ui_measure(label, size)) / 2), (int)(pill.y + (pill.height - size) / 2), size,
            selected ? WHITE : PILL_TEXT);
}

static void draw_menu_hint(MenuHint hint);

void ui_draw_menu(const char *title, const char *const labels[], int count, int selected, MenuHint hint)
{
    MenuLayout m = menu_layout(count);
    float appear = fminf(1.0f, (float)(GetTime() - menu_open_time) / MENU_APPEAR_TIME);
    float eased = 1.0f - (1.0f - appear) * (1.0f - appear) * (1.0f - appear);

    rlPushMatrix();
    rlTranslatef(0.0f, (1.0f - eased) * ui_px(MENU_APPEAR_OFFSET), 0.0f);

    if (title != NULL) {
        draw_centered(title, ui_px(TITLE_Y), ui_px(TITLE_SIZE), GOLD);
    }
    for (int i = 0; i < count && i < PILL_MAX; i++) {
        Rectangle cell = item_rect(m, i);
        float scale = pill_step(i, i == selected ? PILL_SELECTED_SCALE : 1.0f);
        draw_pill(cell, labels[i], m.item_size, i == selected, scale);
    }
    rlDrawRenderBatchActive();
    rlPopMatrix();
    draw_menu_hint(hint);
}

static Vector3 cell_position(GridPos cell)
{
    return (Vector3){ (float)cell.x, (float)cell.y, (float)cell.z };
}

bool ui_level_unlocked(const bool completed[], int index)
{
    return index == 0 || completed[index - 1];
}

static Color pad_color(const bool completed[], int index)
{
    if (completed[index]) {
        return PAD_DONE;
    }
    return ui_level_unlocked(completed, index) ? PAD_OPEN : PAD_LOCKED;
}

void ui_draw_entrances(const Level *map, const bool completed[])
{
    for (int i = 0; i < map->entrance_count; i++) {
        Vector3 pad = cell_position(map->entrances[i]);
        pad.y -= PAD_FLOOR_OFFSET;
        DrawCylinder(pad, PAD_RADIUS, PAD_RADIUS, PAD_HEIGHT, PAD_SLICES, pad_color(completed, i));
    }
}

void ui_draw_portal(GridPos cell, bool open)
{
    Vector3 pad = cell_position(cell);
    pad.y -= PAD_FLOOR_OFFSET;
    DrawCylinder(pad, PAD_RADIUS, PAD_RADIUS, PAD_HEIGHT, PAD_SLICES, open ? PORTAL_OPEN : PAD_LOCKED);
}

static void draw_prompt(const char *prompt)
{
    int prompt_w = ui_measure(prompt, ui_px(PROMPT_SIZE)) + 2 * ui_px(PANEL_PADDING);
    int prompt_y = GetScreenHeight() - ui_px(PROMPT_BOTTOM) - ui_px(PROMPT_SIZE);
    draw_panel(GetScreenWidth() / 2 - prompt_w / 2, prompt_y - ui_px(HUD_PADDING), prompt_w, ui_px(PROMPT_SIZE) + 2 * ui_px(HUD_PADDING));
    draw_centered(prompt, prompt_y, ui_px(PROMPT_SIZE), WHITE);
}

static int key_cap_width(const char *key, int size)
{
    return (int)fmaxf((float)(ui_measure(key, size) + 2 * ui_px(KEY_CAP_PAD)), (float)(size + ui_px(KEY_CAP_PAD)));
}

static void draw_key_cap(const char *key, int x, int y, int size)
{
    int width = key_cap_width(key, size);
    int height = size + ui_px(KEY_CAP_PAD);
    int edge = ui_px(KEY_CAP_OUTLINE);
    Rectangle cap = { (float)x, (float)y, (float)width, (float)height };

    DrawRectangleRounded((Rectangle){ cap.x, cap.y + ui_px(KEY_CAP_SHADOW), cap.width, cap.height }, 0.3f, PANEL_SEGMENTS, KEY_CAP_SHADOW_COLOR);
    DrawRectangleRounded(cap, 0.3f, PANEL_SEGMENTS, KEY_CAP_EDGE);
    DrawRectangleRounded((Rectangle){ cap.x + edge, cap.y + edge, cap.width - 2 * edge, cap.height - 2 * edge }, 0.3f, PANEL_SEGMENTS, KEY_CAP_FILL);
    ui_text(key, x + (width - ui_measure(key, size)) / 2, y + (height - size) / 2, size, KEY_CAP_TEXT);
}

static void draw_outlined_word(const char *word, int x, int y, int size)
{
    int o = ui_px(1);

    for (int dx = -o; dx <= o; dx += o) {
        for (int dy = -o; dy <= o; dy += o) {
            ui_text(word, x + dx, y + dy, size, KEY_CAP_EDGE);
        }
    }
    ui_text(word, x, y, size, WHITE);
}

static int hint_line_width(const char *const keys[], const char *const words[], int count, int size)
{
    int width = 0;

    for (int i = 0; i < count; i++) {
        width += key_cap_width(keys[i], size) + ui_px(HINT_WORD_GAP) + ui_measure(words[i], size);
    }
    return width + (count - 1) * ui_px(HINT_GAP);
}

/* One dark strip, then "[key] word" groups; x,y is the strip's top-left. */
static void draw_hint_line(const char *const keys[], const char *const words[], int count, int x, int y)
{
    int size = ui_px(HINT_KEY_SIZE);
    int pad = ui_px(HINT_PAD);
    int cap_h = size + ui_px(KEY_CAP_PAD);
    int cx = x + pad;

    DrawRectangleRounded((Rectangle){ (float)x, (float)y, (float)(hint_line_width(keys, words, count, size) + 2 * pad), (float)(cap_h + 2 * pad) },
                         0.5f, PANEL_SEGMENTS, HINT_STRIP);
    for (int i = 0; i < count; i++) {
        draw_key_cap(keys[i], cx, y + pad, size);
        cx += key_cap_width(keys[i], size) + ui_px(HINT_WORD_GAP);
        draw_outlined_word(words[i], cx, y + pad + (cap_h - size) / 2, size);
        cx += ui_measure(words[i], size) + ui_px(HINT_GAP);
    }
}

static int hint_strip_y(void)
{
    return GetScreenHeight() - ui_px(HUD_MARGIN) - ui_px(HINT_KEY_SIZE) - ui_px(KEY_CAP_PAD) - 2 * ui_px(HINT_PAD);
}

static void draw_menu_hint(MenuHint hint)
{
    bool mouse = settings_mouse_enabled();
    bool horizontal = hint == MENU_HINT_ROW || hint == MENU_HINT_VOLUME;
    char nav[KEY_NAME_MAX * 3];
    char act[KEY_NAME_MAX * 3];
    const char *keys[3];
    const char *words[3];
    int count = 0;
    int size = ui_px(HINT_KEY_SIZE);

    if (hint == MENU_HINT_CONFIRM_NEW) {
        const char *warning = tr(TXT_HINT_CONFIRM_NEW);
        int pad = ui_px(HINT_PAD);
        int w = ui_measure(warning, size) + 2 * pad;
        int h = size + ui_px(KEY_CAP_PAD) + 2 * pad;

        DrawRectangleRounded((Rectangle){ (float)((GetScreenWidth() - w) / 2), (float)hint_strip_y(), (float)w, (float)h }, 0.5f, PANEL_SEGMENTS, HINT_STRIP);
        draw_outlined_word(warning, (GetScreenWidth() - w) / 2 + pad, hint_strip_y() + pad + ui_px(KEY_CAP_PAD) / 2, size);
        return;
    }
    snprintf(nav, sizeof nav, "%s", tr(horizontal ? TXT_KEY_LEFT_RIGHT : TXT_KEY_UP_DOWN));
    snprintf(act, sizeof act, mouse ? "%s / %s" : "%s", tr(TXT_KEY_ENTER), tr(TXT_KEY_CLICK));
    if (hint == MENU_HINT_WAIT_KEY) {
        keys[count] = tr(TXT_KEY_ANY);
        words[count++] = tr(TXT_HINT_ASSIGN);
    } else if (hint == MENU_HINT_VOLUME) {
        if (mouse) {
            snprintf(nav, sizeof nav, "%s / %s", tr(TXT_KEY_LEFT_RIGHT), tr(TXT_KEY_CLICK));
        }
        keys[count] = nav;
        words[count++] = tr(TXT_HINT_ADJUST);
    } else {
        keys[count] = nav;
        words[count++] = tr(TXT_HINT_CHOOSE);
        keys[count] = act;
        words[count++] = tr(hint == MENU_HINT_SETTINGS ? TXT_HINT_CHANGE : TXT_HINT_CONFIRM);
    }
    keys[count] = tr(TXT_KEY_ESC);
    if (hint == MENU_HINT_WAIT_KEY) {
        words[count++] = tr(TXT_HINT_CANCEL);
    } else {
        words[count++] = tr(hint == MENU_HINT_TITLE || hint == MENU_HINT_ROW ? TXT_HINT_QUIT : TXT_HINT_BACK);
    }
    int width = hint_line_width(keys, words, count, size) + 2 * ui_px(HINT_PAD);
    draw_hint_line(keys, words, count, (GetScreenWidth() - width) / 2, hint_strip_y());
}

static void draw_tex_or_dot(Texture2D texture, int x, int y, int size, Color dot);

static void draw_map_label(Rectangle box, const char *label, int size, bool done, bool unlocked, bool challenge)
{
    int o = ui_px(LABEL_OUTLINE);
    Color fill = done ? LABEL_DONE_FILL : (unlocked ? KEY_CAP_FILL : LABEL_LOCKED_FILL);

    DrawRectangleRounded((Rectangle){ box.x - o, box.y - o, box.width + 2 * o, box.height + 2 * o }, 1.0f, PANEL_SEGMENTS * 2, KEY_CAP_EDGE);
    DrawRectangleRounded(box, 1.0f, PANEL_SEGMENTS * 2, fill);
    ui_text(label, (int)(box.x + (box.width - ui_measure(label, size)) / 2), (int)(box.y + (box.height - size) / 2), size,
            unlocked ? KEY_CAP_TEXT : LABEL_LOCKED_TEXT);
    if (challenge) {
        int m = (int)(box.height * MEDAL_LABEL_SHARE * 2.0f);
        draw_tex_or_dot(medal, (int)(box.x + box.width - m * 0.6f), (int)(box.y - m * 0.4f), m, GOLD);
    }
}

static int compare_label_y(const void *a, const void *b)
{
    float ya = ((const Rectangle *)a)->y;
    float yb = ((const Rectangle *)b)->y;

    return (ya < yb) - (ya > yb);
}

/* Lowest label first; each next one climbs until it no longer overlaps a placed one. */
static void push_labels_up(Rectangle boxes[], int order[], int count)
{
    for (int n = 1; n < count; n++) {
        bool moved = true;

        while (moved) {
            moved = false;
            for (int m = 0; m < n; m++) {
                if (CheckCollisionRecs(boxes[order[n]], boxes[order[m]])) {
                    boxes[order[n]].y = boxes[order[m]].y - boxes[order[n]].height - ui_px(LABEL_OUTLINE);
                    moved = true;
                }
            }
        }
    }
}

static void draw_map_labels(Camera3D camera, const Level *map, const bool completed[])
{
    Rectangle boxes[LEVEL_MAX_ENTRANCES];
    Rectangle sorted[LEVEL_MAX_ENTRANCES];
    int order[LEVEL_MAX_ENTRANCES];
    int size = ui_px(LABEL_SIZE);
    int count = map->entrance_count < LEVEL_MAX_ENTRANCES ? map->entrance_count : LEVEL_MAX_ENTRANCES;

    for (int i = 0; i < count; i++) {
        Vector3 above = cell_position(map->entrances[i]);
        above.y += LABEL_HEIGHT;
        Vector2 screen = GetWorldToScreen(above, camera);
        int w = ui_measure(TextFormat("%d", i + 1), size) + 2 * ui_px(LABEL_PAD_X);

        boxes[i] = (Rectangle){ screen.x - w / 2.0f, screen.y, (float)w, (float)(size + 2 * ui_px(LABEL_PAD_Y)) };
        sorted[i] = boxes[i];
        sorted[i].x = (float)i;
    }
    qsort(sorted, (size_t)count, sizeof(Rectangle), compare_label_y);
    for (int i = 0; i < count; i++) {
        order[i] = (int)sorted[i].x;
    }
    push_labels_up(boxes, order, count);
    for (int i = 0; i < count; i++) {
        draw_map_label(boxes[i], TextFormat("%d", i + 1), size, completed[i], ui_level_unlocked(completed, i), map_medals != NULL && map_medals[i]);
    }
}

void ui_draw_map_hud(Camera3D camera, const Level *map, const bool completed[], int entrance_here, const char *portal_prompt,
                     bool show_hints)
{
    draw_map_labels(camera, map, completed);
    char walk[KEY_NAME_MAX * 4 + 1];
    const Action walk_actions[4] = { ACTION_UP, ACTION_LEFT, ACTION_DOWN, ACTION_RIGHT };
    walk[0] = '\0';
    for (int i = 0; i < 4; i++) {
        strncat(walk, settings_key_name(settings_key(walk_actions[i])), KEY_NAME_MAX);
    }
    const char *keys[] = { walk, tr(TXT_KEY_ARROWS), settings_key_name(settings_key(ACTION_CAMERA_VIEW)), tr(TXT_KEY_ESC) };
    const char *words[] = { tr(TXT_HINT_WALK), tr(TXT_HINT_CAMERA), tr(TXT_HINT_VIEW), tr(TXT_HINT_PAUSE) };
    if (show_hints) {
        draw_hint_line(keys, words, 4, ui_px(HUD_MARGIN), hint_strip_y());
    }
    if (entrance_here >= 0) {
        draw_prompt(ui_level_unlocked(completed, entrance_here)
            ? TextFormat(tr(TXT_MAP_LEVEL_PROMPT), entrance_here + 1)
            : TextFormat(tr(TXT_MAP_LEVEL_LOCKED), entrance_here + 1, entrance_here));
    } else if (portal_prompt != NULL) {
        draw_prompt(portal_prompt);
    }
}

void hud_draw(bool show_hints)
{
    const char *keys[] = { settings_key_name(settings_key(ACTION_RESTART)), settings_key_name(settings_key(ACTION_CAMERA_VIEW)),
                           tr(TXT_KEY_ESC) };
    const char *words[] = { tr(TXT_HINT_RESTART), tr(TXT_HINT_VIEW), tr(TXT_HINT_PAUSE) };

    if (show_hints) {
        draw_hint_line(keys, words, 3, ui_px(HUD_MARGIN), hint_strip_y());
    }
}

static void draw_texture_at(Texture2D texture, Rectangle source, int x, int y, int size, Color tint)
{
    Rectangle dest = { (float)x, (float)y, (float)size, (float)size };

    DrawTexturePro(texture, source, dest, (Vector2){ 0.0f, 0.0f }, 0.0f, tint);
}

static void draw_hud_number(const char *text, int x, int y, int size)
{
    int outline = ui_px(HUD_NUMBER_OUTLINE);

    for (int dx = -outline; dx <= outline; dx++) {
        for (int dy = -outline; dy <= outline; dy++) {
            if (dx * dx + dy * dy <= outline * outline) {
                ui_text(text, x + dx, y + dy, size, HUD_OUTLINE_COLOR);
            }
        }
    }
    ui_text(text, x, y, size, HUD_NUMBER_COLOR);
}

static void draw_portrait(int x, int y, int size)
{
    bool playing = shot_playing(shot_kind, shot_start);
    double since = GetTime() - shot_start;
    Texture2D sheet = playing ? shot_sheet(shot_kind) : portrait_idle;
    double time = playing ? since : GetTime();

    if (!playing && portrait_worried_on && IsTextureValid(portrait_worried)) {
        sheet = portrait_worried;
    }
    if (!IsTextureValid(sheet)) {
        if (IsTextureValid(portrait)) {
            Rectangle full = { 0.0f, 0.0f, (float)portrait.width, (float)portrait.height };
            draw_texture_at(portrait, full, x, y, size, WHITE);
        }
        return;
    }
    if (playing && since < PORTRAIT_SQUASH_TIME) {
        float grow = PORTRAIT_SQUASH - (PORTRAIT_SQUASH - 1.0f) * (float)(since / PORTRAIT_SQUASH_TIME);
        int bigger = (int)(size * grow);
        x -= (bigger - size) / 2;
        y -= (bigger - size) / 2;
        size = bigger;
    }
    if (playing && shot_kind == PORTRAIT_HURT) {
        x += (int)(sinf((float)since * PORTRAIT_SHAKE_HZ) * ui_px(PORTRAIT_HURT_SHAKE));
    }
    int frames = sheet.width / sheet.height;
    int frame = (int)(time * PORTRAIT_FPS) % frames;
    Rectangle source = { (float)(frame * sheet.height), 0.0f, (float)sheet.height, (float)sheet.height };
    draw_texture_at(sheet, source, x, y, size, WHITE);
}

static int portrait_bottom(void)
{
    return ui_px(HUD_MARGIN) + ui_px(PORTRAIT_SIZE);
}

void ui_draw_lives(int lives)
{
    int size = ui_px(PORTRAIT_SIZE);
    int x = ui_px(HUD_MARGIN);
    int y = ui_px(HUD_MARGIN);
    int number = ui_px(HUD_NUMBER_SIZE);

    ui_portrait_set_worried(lives == 1);
    draw_portrait(x, y, size);
    draw_hud_number(TextFormat("×%d", lives), x + size + ui_px(HUD_PADDING), y + (size - number) / 2, number);
}

static void draw_icon(bool full, int x, int y, int size)
{
    Texture2D texture = full ? icon_full : icon_empty;

    if (IsTextureValid(texture)) {
        Rectangle source = { 0.0f, 0.0f, (float)texture.width, (float)texture.height };
        draw_texture_at(texture, source, x, y, size, WHITE);
        return;
    }
    Vector2 center = { x + size / 2.0f, y + size / 2.0f };
    DrawCircleV(center, size / 3.0f, full ? SKYBLUE : Fade(WHITE, 0.4f));
}

void ui_draw_collectible_slots(int count, const bool owned[], const float pop_ages[])
{
    int size = ui_px(ICON_SIZE);
    int x = ui_px(HUD_MARGIN);
    int y = portrait_bottom() + ui_px(ICON_GAP);

    for (int i = 0; i < count; i++) {
        float age = pop_ages[i];
        float pop = (age >= 0.0f && age < ICON_POP_TIME) ? sinf(PI * age / ICON_POP_TIME) * ICON_POP_AMOUNT : 0.0f;
        int scaled = (int)(size * (1.0f + pop));
        int offset = (scaled - size) / 2;
        draw_icon(owned[i], x + i * (size + ui_px(ICON_GAP)) - offset, y - offset, scaled);
    }
}

static void draw_tex_or_dot(Texture2D texture, int x, int y, int size, Color dot)
{
    if (IsTextureValid(texture)) {
        draw_texture_at(texture, (Rectangle){ 0.0f, 0.0f, (float)texture.width, (float)texture.height }, x, y, size, WHITE);
    } else {
        DrawCircleV((Vector2){ x + size / 2.0f, y + size / 2.0f }, size / 3.0f, dot);
    }
}

/* Petal counter, one row under the lotus slots. */
void ui_draw_petals(int count, float pop_age)
{
    int size = ui_px(ICON_SIZE);
    int x = ui_px(HUD_MARGIN);
    int y = portrait_bottom() + 2 * ui_px(ICON_GAP) + size;
    int number = ui_px(HUD_NUMBER_SIZE) * 3 / 4;
    float pop = (pop_age >= 0.0f && pop_age < ICON_POP_TIME) ? sinf(PI * pop_age / ICON_POP_TIME) * ICON_POP_AMOUNT : 0.0f;
    int scaled = (int)(size * (1.0f + pop));
    int offset = (scaled - size) / 2;

    draw_tex_or_dot(petal_icon, x - offset, y - offset, scaled, GOLD);
    draw_hud_number(TextFormat("×%d", count), x + size + ui_px(HUD_PADDING), y + (size - number) / 2, number);
}

void ui_set_map_medals(const bool *done)
{
    map_medals = done;
}

/* One centered line under the pause title card (row 1, 2, ...). */
void ui_draw_summary_line(const char *text, int row)
{
    int size = ui_px(SUMMARY_TEXT_SIZE);
    int y = (int)(GetScreenHeight() * CARD_HEIGHT) + ui_px(CARD_SIZE) + row * (size + ui_px(ICON_GAP));

    draw_centered(text, y, size, WHITE);
}

/* Victory plate under the stamp: medal, challenge text, result. result 1 = cleared, 2 = failed. */
void ui_draw_challenge_plate(const char *text, int result, float age)
{
    float t = (age - PLATE_DELAY) / PLATE_POP_TIME;

    if (t <= 0.0f) {
        return;
    }
    t = fminf(t, 1.0f);
    const char *status = tr(result == 1 ? TXT_CHALLENGE_DONE : TXT_CHALLENGE_FAILED);
    int size = ui_px(PLATE_TEXT_SIZE);
    int medal_size = ui_px(PLATE_MEDAL_SIZE);
    int pad = ui_px(PLATE_PAD);
    int width = fmaxf((float)ui_measure(text, size), (float)ui_measure(status, size)) + medal_size + 3 * pad;
    int height = 2 * size + 2 * pad + ui_px(ICON_GAP);
    float pop = 0.6f + 0.4f * (1.0f - (1.0f - t) * (1.0f - t)) + (result == 1 ? sinf(t * PI) * 0.12f : 0.0f);
    Rectangle plate = { (GetScreenWidth() - width * pop) / 2.0f, GetScreenHeight() * PLATE_Y_RATIO, width * pop, height * pop };
    float edge = ui_px(CARD_OUTLINE) * pop;

    DrawRectangleRounded((Rectangle){ plate.x - edge, plate.y - edge, plate.width + 2 * edge, plate.height + 2 * edge }, 0.3f, PANEL_SEGMENTS, CARD_EDGE);
    DrawRectangleRounded(plate, 0.3f, PANEL_SEGMENTS, CARD_FILL);
    int ms = (int)(medal_size * pop);
    draw_tex_or_dot(result == 1 ? medal : medal_empty, (int)(plate.x + pad * pop), (int)(plate.y + (plate.height - ms) / 2), ms, GOLD);
    int tx = (int)(plate.x + (2 * pad) * pop + ms);
    int ts = (int)(size * pop);
    ui_text(text, tx, (int)(plate.y + pad * pop), ts, CARD_TEXT);
    ui_text(status, tx, (int)(plate.y + pad * pop) + ts + (int)(ui_px(ICON_GAP) * pop), ts, result == 1 ? STAMP_GOLD : CARD_TEXT);
}

void ui_draw_level_card(const char *text, float alpha)
{
    draw_centered(text, (int)(GetScreenHeight() * CARD_HEIGHT), ui_px(CARD_SIZE), Fade(GOLD, alpha));
}

void ui_draw_map_counters(int seeds, int collectibles, int petals)
{
    int size = ui_px(MAP_ICON_SIZE);
    int number = ui_px(HUD_NUMBER_SIZE) * 3 / 4;
    int pad = ui_px(HUD_PADDING);
    int x = ui_px(HUD_MARGIN);
    int y = ui_px(HUD_MARGIN);
    if (IsTextureValid(seed_icon)) {
        Rectangle source = { 0.0f, 0.0f, (float)seed_icon.width, (float)seed_icon.height };
        draw_texture_at(seed_icon, source, x, y, size, WHITE);
    } else {
        Vector2 seed = { x + size / 2.0f, y + size / 2.0f };
        DrawCircleV(seed, (float)ui_px(SEED_ICON_RADIUS) + 2.0f, HUD_OUTLINE_COLOR);
        DrawCircleV(seed, (float)ui_px(SEED_ICON_RADIUS), GOLD);
    }
    draw_hud_number(TextFormat("×%d", seeds), x + size + pad, y + (size - number) / 2, number);
    y += size + ui_px(ICON_GAP);
    draw_icon(true, x, y, size);
    draw_hud_number(TextFormat("×%d", collectibles), x + size + pad, y + (size - number) / 2, number);
    y += size + ui_px(ICON_GAP);
    draw_tex_or_dot(petal_icon, x, y, size, GOLD);
    draw_hud_number(TextFormat("×%d", petals), x + size + pad, y + (size - number) / 2, number);
}

static char card_title[64];
static char card_challenge[96];
static int card_level;
static float card_age = 1000.0f;

void ui_title_card_start(const char *title, int level_number)
{
    snprintf(card_title, sizeof card_title, "%s", title);
    card_level = level_number;
    card_challenge[0] = '\0';
    card_age = 0.0f;
    pill_scale[PILL_MAX] = 0.0f;
    pill_velocity[PILL_MAX] = 0.0f;
}

void ui_title_card_set_challenge(const char *text)
{
    snprintf(card_challenge, sizeof card_challenge, "%s", text != NULL ? text : "");
}

static void draw_card_tail(Rectangle plate, bool left, float scale)
{
    float tail = ui_px(CARD_TAIL) * scale;
    float overlap = ui_px(CARD_TAIL_OVERLAP) * scale;
    float top = plate.y + plate.height * 0.2f;
    float bottom = plate.y + plate.height * 0.8f;
    float mid = plate.y + plate.height * 0.5f;

    if (left) {
        DrawTriangle((Vector2){ plate.x + overlap, top }, (Vector2){ plate.x - tail, mid }, (Vector2){ plate.x + overlap, bottom }, CARD_TAIL_FILL);
    } else {
        float edge = plate.x + plate.width - overlap;
        DrawTriangle((Vector2){ edge, top }, (Vector2){ edge, bottom }, (Vector2){ plate.x + plate.width + tail, mid }, CARD_TAIL_FILL);
    }
}

void ui_title_card_draw(void)
{
    float total = CARD_POP_TIME + CARD_HOLD_TIME + CARD_OUT_TIME;

    if (card_age >= total) {
        return;
    }
    card_age += fminf(GetFrameTime(), PILL_MAX_DT);
    float out = fminf(1.0f, fmaxf(0.0f, (card_age - CARD_POP_TIME - CARD_HOLD_TIME) / CARD_OUT_TIME));
    /* pop-out: ease-in-back shrink, everything opaque (stacked translucent layers looked like a grey box) */
    float scale = out > 0.0f ? 1.0f - out * out * ((CARD_OUT_BACK + 1.0f) * out - CARD_OUT_BACK) : pill_step(PILL_MAX, 1.0f);
    if (scale <= 0.0f) {
        return;
    }
    int name_size = (int)(ui_px(CARD_NAME_SIZE) * scale);
    int sub_size = (int)(ui_px(CARD_SUB_SIZE) * scale);
    const char *sub = card_level > 0 ? TextFormat(tr(TXT_CARD_LEVEL), card_level) : NULL;
    int text_w = ui_measure(card_title, name_size);
    int sub_h = sub != NULL ? sub_size + (int)(ui_px(CARD_SUB_GAP) * scale) : 0;
    int goal_size = (int)(ui_px(CARD_CHALLENGE_SIZE) * scale);
    const char *goal = card_challenge[0] != '\0' ? TextFormat(tr(TXT_CHALLENGE_LABEL), card_challenge) : NULL;
    int goal_h = goal != NULL ? goal_size + (int)(ui_px(CARD_SUB_GAP) * scale) : 0;

    if (goal != NULL && ui_measure(goal, goal_size) > text_w) {
        text_w = ui_measure(goal, goal_size);
    }

    if (sub != NULL && ui_measure(sub, sub_size) > text_w) {
        text_w = ui_measure(sub, sub_size);
    }
    Rectangle plate = { 0.0f, 0.0f, text_w + 2.0f * ui_px(CARD_PAD_X) * scale, name_size + sub_h + goal_h + 2.0f * ui_px(CARD_PAD_Y) * scale };
    float cx = GetScreenWidth() / 2.0f;
    float cy = GetScreenHeight() * CARD_TOP_RATIO - ui_px(CARD_RISE) * out + plate.height / 2.0f;
    float edge = ui_px(CARD_OUTLINE) * scale;

    plate.x = cx - plate.width / 2.0f;
    plate.y = cy - plate.height / 2.0f;
    draw_card_tail(plate, true, scale);
    draw_card_tail(plate, false, scale);
    DrawRectangleRounded((Rectangle){ plate.x - edge, plate.y - edge, plate.width + 2 * edge, plate.height + 2 * edge }, 0.3f, PANEL_SEGMENTS, CARD_EDGE);
    DrawRectangleRounded(plate, 0.3f, PANEL_SEGMENTS, CARD_FILL);
    int y = (int)(plate.y + ui_px(CARD_PAD_Y) * scale);
    if (sub != NULL) {
        ui_text(sub, (int)(cx - ui_measure(sub, sub_size) / 2.0f), y, sub_size, CARD_TEXT);
        y += sub_h;
    }
    ui_text(card_title, (int)(cx - ui_measure(card_title, name_size) / 2.0f), y, name_size, CARD_TEXT);
    if (goal != NULL) {
        y += name_size + (int)(ui_px(CARD_SUB_GAP) * scale);
        ui_text(goal, (int)(cx - ui_measure(goal, goal_size) / 2.0f), y, goal_size, CARD_TEXT);
    }
}
