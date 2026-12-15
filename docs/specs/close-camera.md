# Point 1: close follow camera

## Goal

Alexy approved: the camera is too far, Sprout is about 15 px tall. Default to a close camera that follows Sprout
(readable, like Toad), with a key to switch to today's overview. Keep the 45° yaw steps and the 3 tilts.

Professional reference: Captain Toad has exactly two zoom levels on one button (close follow / whole diorama), the close
one keeps the character about a tenth of the screen tall, the camera glides, and the character shows as a silhouette
through walls. A level starts by showing the diorama, then the camera settles on the hero.

## Decision

- **Two views, one toggle**: `CLOSE` (default) and `OVERVIEW` (today's framing, `orbit_camera_fit_bounds`). One
  session-wide flag in `Game` (`camera_close`), kept across levels and the map, not saved.
- **Close distance 8.0** units, FOV 45: Sprout is 0.73 units tall (`PLAYER_SCALE` 0.7 × 1.04), so about 11 % of the
  screen height (80 px at 720p, 120 px at 1080p). If the overview distance is smaller than 8 (tiny level), close = overview.
- **Target**: close view targets `player.position + (0, 0.35, 0)` with weight 1 (overview keeps weight 0.35 toward the
  level center). Follow speed 4.0 (today 3.0) with exponential smoothing, as now.
- **Distance is smoothed**: `OrbitCamera` gets `distance_goal`; `distance` springs toward it (reuse `spring_step`,
  critically damped is fine). The wheel edits `distance_goal` within `[DISTANCE_MIN, overview distance]`; the toggle sets
  the goal to the preset of the other view.
- **Level intro pull-in**: on entering a level or the map, the camera starts in the overview (target = level center,
  distance = overview) and holds 1.2 s (the title card is visible), then glides to the close view if `camera_close`.
  Any movement key cuts the hold short. Costs nothing; serves pillar 1 (observe first).
- **Rebindable key**, default `C`, new action `ACTION_CAMERA_VIEW` in `settings` (settings file version 7 with
  migration). Hints: in a level "C vue", on the map "C vue" next to the arrows.
- **Sprout silhouette when hidden**: with a close camera, towers often hide him. Draw Sprout once with depth test off in a
  flat color, then normally: visible pixels overwrite the silhouette, hidden ones keep it. One extra draw of Sprout
  (about 6 k vertices), under 0.1 ms.
- Victory zoom stays `VICTORY_ZOOM × current goal`, clamped to `DISTANCE_MIN`.

Rejected: a free orbit with the mouse (not asked, breaks the 45° steps), auto-rotating the camera around occluders (fights
the player's own choice of angle; Toad does not do it), a third zoom level (one toggle is what Toad does).

## Codeur tasks

1. `src/core/camera.h/.c`: add `float distance_goal;` to `OrbitCamera`; `orbit_camera_update` springs `distance` to it
   and the wheel moves the goal. `orbit_camera_fit` / `orbit_camera_fit_bounds` set both. Add
   `void orbit_camera_set_goal(OrbitCamera *oc, float distance)`.
2. `src/game/game.c`:
   - constants at the top: `CAMERA_CLOSE_DISTANCE 8.0f`, `CAMERA_CLOSE_LIFT 0.35f`, `CAMERA_CLOSE_FOLLOW_SPEED 4.0f`,
     `CAMERA_INTRO_HOLD 1.2f`;
   - `Game` gains `bool camera_close` (init true) and `float camera_intro`;
   - `start_world_level`: overview fit for every level **and the map** (today the map uses `orbit_camera_fit`; use
     `fit_bounds` with the island base depth from point 2 included in `min.y`), store it in `g->camera_distance`,
     `camera_intro = CAMERA_INTRO_HOLD`;
   - `follow_player`: during the intro keep the overview; after it, target and goal depend on `camera_close`;
   - toggle on `IsKeyPressed(settings_key(ACTION_CAMERA_VIEW))` in `STATE_PLAYING` and `STATE_MAP` (not during the
     rocket launch, not in the editor). Play `SFX_UI_MOVE`.
3. `src/core/settings.c/.h`: `ACTION_CAMERA_VIEW`, default `KEY_C`, name `TXT_ACTION_VIEW`. The old layouts
   (`SettingsNoShake`, ...) use `keys[ACTION_COUNT]`: introduce `#define LEGACY_ACTION_COUNT 5` for all of them plus a
   new `SettingsNoViewKey` (version 6 layout), migrate v6 → v7 by copying the 5 keys and adding `KEY_C`. Keep the
   conflict swap working (test exists: `test_key_rebind_swaps_conflict`; add one for the new action).
4. `src/core/i18n.c/.h`: `TXT_ACTION_VIEW` { "Changer de vue", "Toggle view" }, `TXT_HINT_VIEW` { "vue", "view" }.
   `hud_draw` and `ui_draw_map_hud` add the key cap + word.
5. Silhouette: `src/render/lighting.c` gets a `uniform vec4 flatColor` (alpha 0 = off): when on, `finalColor = flatColor`
   right after the `depthOnly` test. `player_draw_silhouette(const Player*)` in `player.c`: `rlDrawRenderBatchActive()`,
   `rlDisableDepthTest()`, `rlDisableDepthMask()`, set flat color `(0.20, 0.25, 0.45, 0.55)` with alpha blending, draw
   Sprout, restore. Call it in `draw_world` right before `player_draw` when `show_player` and not `shadow_pass`. Skip it
   on the title scene.
6. Tests: none needed for the camera math beyond the settings migration test. Check with the runner.

## Level-designer tasks

None.

## Done when

- `uv run tools/play.py --level 1 3 --size 1920x1080 "wait 0.5" "shot intro" "wait 2.5" "shot close" "key c" "wait 1"
  "shot overview" "key c" "hold w 1.5" "shot follow" "perf 10"`: `intro` shows the whole level, `close` shows Sprout about
  120 px tall, `overview` matches today's framing, `follow` keeps Sprout near the center.
- A shot with Sprout behind the level 3 tower shows his silhouette.
- Settings menu lists "Changer de vue : C"; an old `settings.dat` v6 loads with its keys intact.
- Budget of `toad-pass-2.md`.

## Decisions taken

- Default close everywhere, including the world map (labels stay on screen when the pads are visible). If the map feels
  cramped, make the map default to overview: one line in `start_world_level`.
- 8.0 units / 11 % of the screen; intro hold 1.2 s; silhouette color dark blue at 55 %.
- View choice is not saved between sessions.

## Blockers

None.
