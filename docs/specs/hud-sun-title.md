# HUD, sun and title polish

## Goal
Alexy, on the world 2 map (fullscreen 1920x1080):
1. Shadows disagree with the visible sun: either remove the sun or make it the real light source.
2. Bottom key hints are not readable: remove them or make them readable without getting big.
3. The "Banquise" title (map top-left, and "Banquise - Niveau 3" in levels) looks cheap: do something pro, Toad-like.
Also: map labels 2/3 and 4/5 overlap.

Reference: Captain Toad shows a level-name card when a stage opens (big plate, pops in, leaves after ~2 s, no
permanent title on screen), button prompts as small key/button icons next to a short word, and its light visibly
comes from where the sun is.

## Decision
1. **Sun = light.** Keep the sun, place it from the shadow light direction. `lighting_sun_direction()` stays the single
   source of truth (shadows and shading unchanged, no visual regression on lit scenes). In the backdrop loader, the sky
   element named `sun` keeps its distance (length of its `.sky` x y z) and scale, but its position becomes
   `lighting_sun_direction() * distance` in the same frame as the other sky elements. Rejected: removing the sun (loses
   the art); a per-level light direction read from `.sky` (touches shadow fitting, every level, more risk). If the sun
   then sits above the frame at some camera angles, that is correct: the light comes from above, as in Toad. Cost: zero.
2. **Hints = key caps on a strip.** Each binding is a small key cap (light rounded rect, dark outline, 2 px drop shadow,
   dark key text) followed by its action word in white with a dark 1 px outline; the whole line sits on one
   semi-transparent dark rounded strip (black, alpha 120). Same height class as now (text 22 px at 1080p via `ui_px`).
   Rejected: removing them (new players need walk/camera keys); bigger text alone (still unreadable on snow).
   Cost: a few rectangles per frame.
3. **Title = entry card, then gone.** Remove the permanent title panels (`draw_title_panel` on the map, the top-centre
   panel in `hud_draw`). On entering a map or a level (not on restart, not on unpause), show a centred card in the upper
   third: a cream plate (250,240,215) with a 4 px brown outline (90,60,40), two ribbon tails (triangles, darker cream
   220,200,165) on its sides, the world name in dark brown (70,45,30) at 64 px, and for levels a smaller line above it
   (`TXT_CARD_LEVEL`, "Niveau %d" / "Level %d", 28 px). Animation: scale pop with overshoot 0 -> 1 in 0.3 s (reuse the
   existing pill spring in `ui.c`), hold 1.8 s, fade + rise 20 px out in 0.4 s. Rejected: shrinking into a corner plate
   (keeps clutter Alexy dislikes); a textured banner asset (level-designer work for little gain). Cost: negligible.
4. **Map labels without overlap.** Draw each entrance label as a small pill (reuse key-cap style: cream fill, dark
   text; gold fill when completed; grey when locked). After projecting all labels, sort by screen y and push each label
   up while its rect intersects an already placed one (N <= ~12, O(N^2) is fine).

## Codeur tasks
- `src/render/backdrop.c`: in the `.sky` element loading (where `name == "sun"` with 6 numbers), override the position as
  in decision 1. Check that sky elements share the frame used by the shadow direction (world space, y up); if sky
  elements are relative to a centre, add the direction to that centre.
- `src/ui/ui.c`:
  - new `static void draw_key_cap(const char *key, int x, int y, int size)` and
    `static int draw_hint_line(const char *keys[], const char *words[], int count, int x, int y)` drawing decision 2;
    use them in `ui_draw_map_hud` (walk: the four walk keys in one cap each or one cap "ZQSD"-style string as today;
    camera: `TXT_KEY_ARROWS`; pause: Esc key name) and in `hud_draw` (restart key, pause).
  - delete `draw_title_panel` and the title panel in `hud_draw`; add `void ui_title_card_start(const char *title, int level_number)`
    (level_number 0 = map, no subtitle) and `void ui_title_card_draw(void)` (time from `GetFrameTime()`, clamp like `PILL_MAX_DT`).
  - labels: decision 4 inside `ui_draw_map_hud`.
  - All new sizes/colors/timings as named `static const` at the top of `ui.c`, like the existing ones.
- `src/ui/ui.h`: declare the two card functions.
- `src/game/game.c` / `game_draw.c`: call `ui_title_card_start` where a map or level is loaded from outside (map load,
  level enter from map, `--level` start); not from restart/death respawn. Call `ui_title_card_draw()` last in the HUD pass.
  The lotus/lives counters placed under the old title (`COUNTER_GAP` around ui.c:678) move up to `HUD_MARGIN`.
- `src/core/i18n.c/.h`: split `TXT_MAP_WALK_HINT` and `TXT_HUD_HINT` into words: `TXT_HINT_WALK` (marcher/walk),
  `TXT_HINT_CAMERA` (caméra/camera), `TXT_HINT_PAUSE` (pause/pause), `TXT_HINT_RESTART` (recommencer/restart),
  `TXT_KEY_ARROWS` (Flèches/Arrows), `TXT_CARD_LEVEL` (Niveau %d/Level %d). Remove now-unused keys (`TXT_HUD_TITLE` if unused).
  `make test` i18n check must pass.
- No change to movement, so no new movement test; the solver is unaffected.

## Level-designer tasks
None.

## Order
backdrop sun (independent) || ui.c hints + labels || title card (touches game.c). One codeur can do them in that order.

## Done when
- `make` warning-free, `make test` green.
- `uv run tools/play.py --level 2 0 "wait 0.5" "shot card" "wait 3" "shot map"` (world 2 map; adapt to the map
  argument play.py uses): `card` shows the plate centred, `map` shows no title, the sun on the side the shadows point
  away from, readable key caps bottom-left on snow, no overlapping labels.
- Same for `--level 2 3`: card "Niveau 3 / Banquise", then clean HUD; restart (R) does not show the card again.
- Fullscreen 1920x1080 FPS unchanged (>= 60) on the target machine.

## Decisions taken
- Light direction stays global and fixed; only the sun moves. Per-level light direction is possible later.
- No permanent world/level title on screen (Toad does the same). The pause menu could show it later if missed.
- Hints always visible (no auto-fade), on a dark strip.
- Card colours cream/brown for every world (not per-world tint).

## Blockers
None.
