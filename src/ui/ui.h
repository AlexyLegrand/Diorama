#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "raylib.h"
#include "world/level.h"

float ui_scale(void);

int ui_px(int pixels);

void ui_load_font(void);

void ui_unload_font(void);

void ui_load_hud(void);

void ui_unload_hud(void);

void ui_draw_lives(int lives);

void ui_draw_collectible_slots(int count, const bool owned[], const float pop_ages[]);

void ui_draw_level_card(const char *text, float alpha);

void ui_menu_restart_animation(void);

void ui_draw_map_counters(int seeds, int collectibles, int petals);

void ui_draw_petals(int count, float pop_age);

/* Medal dots on the map labels: done[i] per entrance (the array must outlive the frame). */
void ui_set_map_medals(const bool *done);

void ui_draw_summary_line(const char *text, int row);

/* result: 1 cleared, 2 failed; age: seconds since victory. */
void ui_draw_challenge_plate(const char *text, int result, float age);

/* Third line of the level title card (NULL clears it). */
void ui_title_card_set_challenge(const char *text);

void ui_set_collectible_hue(float hue);

typedef enum { PORTRAIT_HAPPY, PORTRAIT_HURT, PORTRAIT_WAVE } PortraitShot;

/* Plays a one-shot expression; a lower priority one (hurt > happy > wave) is ignored while a higher one plays. */
void ui_portrait_play(PortraitShot shot);

/* Looping worried face (one life left) instead of idle. */
void ui_portrait_set_worried(bool worried);

void ui_text(const char *text, int x, int y, int size, Color color);

int ui_measure(const char *text, int size);

typedef enum {
    MENU_ANCHOR_CENTER,
    MENU_ANCHOR_BOTTOM,
    MENU_ANCHOR_LEFT /* vertical column on the left third (title screen) */
} MenuAnchor;

void ui_set_menu_anchor(MenuAnchor anchor);

/* Fill of the selected pill (the current world color). */
void ui_set_menu_color(Color color);

bool ui_menu_is_left(void);

bool ui_menu_is_row(void);

int ui_navigate(int selected, int count);

bool ui_confirm_pressed(void);

int ui_menu_hovered(int count);

bool ui_menu_clicked(int count);

typedef enum {
    MENU_HINT_LIST,
    MENU_HINT_TITLE,
    MENU_HINT_ROW,
    MENU_HINT_CONFIRM_NEW,
    MENU_HINT_SETTINGS,
    MENU_HINT_VOLUME,
    MENU_HINT_WAIT_KEY
} MenuHint;

void ui_draw_menu(const char *title, const char *const labels[], int count, int selected, MenuHint hint);

bool ui_level_unlocked(const bool completed[], int index);

void ui_draw_entrances(const Level *map, const bool completed[]);

void ui_draw_portal(GridPos cell, bool open);

void ui_draw_map_hud(Camera3D camera, const Level *map, const bool completed[], int entrance_here,
                     const char *portal_prompt, bool show_hints);

void hud_draw(bool show_hints);

/* Toad-style entry plate: level_number 0 = world map (no subtitle). Drawn by ui_title_card_draw. */
void ui_title_card_start(const char *title, int level_number);
void ui_title_card_draw(void);


#endif
