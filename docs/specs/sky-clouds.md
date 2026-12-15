# Point 3: sky and clouds

## Goal

Alexy approved: big low-poly pink cloud blobs look like rocks, fill the screen and cast grey shadows; the warm gradient of
the `.sky` files is invisible from the default camera (only blue shows). Want: a soft distant sea of clouds, fewer near
clouds, no cloud-on-cloud shadows, the warm gradient visible behind the level.

Reference: `v0Vl2y` and `maxresdefault` (soft clouds far away, golden-hour sky behind the diorama).

## Decision (causes found in the code)

1. **The gradient is hidden by the dome.** `sky_draw_background` draws the screen gradient, then `backdrop_draw_dome`
   draws `sky_dome.glb` (vertex colors, blue) over the whole screen. Remove the dome draw and its load. The title scene has
   no `sky` line and gets the default constants of `sky.c`. Saves a full-screen overdraw.
2. **Clouds are lit like blocks**: full lambert (dark grey on the side away from the sun) and they sample the island's
   shadow map. Add a **sky mode** to the lighting shader for every backdrop element: no shadow lookup, wrapped diffuse
   `0.55 + 0.45 · dot(n, l)`, rim kept, and its own fog toward the fog color with `SKY_FOG_NEAR 18`, `SKY_FOG_FAR 70`
   (distance to the camera) so far clouds melt into the warm horizon. Clouds additionally mix their albedo 25 % toward the
   fog color (warm, not pink-grey). Floating islands use sky mode without the cloud tint.
3. **The cloud sea model is a blob field** (52×50 units, faceted). The level-designer replaces it with a soft carpet.
4. **Too many near clouds** in the `.sky` files: the level-designer thins them out (rules below).

Rejected: a 3D sky shader by view elevation (at a 45° down camera the whole view is below the horizon, so the warm band
would never show; the screen-space gradient is what makes the warm tone visible), volumetric or billboard clouds (cost,
and low-poly is the art direction).

Cost: removing the dome saves one full-screen pass; sky mode skips 4 shadow taps per cloud fragment. Net gain.

## Codeur tasks

1. `src/render/backdrop.c`: delete `dome`, `DOME_PATH`, `backdrop_draw_dome` (and its call in `game_draw.c`).
   `backdrop_draw` wraps its draws in `lighting_set_sky(SKY_MODE_CLOUD)` for cloud kinds and the cloud sea,
   `SKY_MODE_OBJECT` for floating islands and birds, then `SKY_MODE_OFF`.
2. `src/render/lighting.c/.h`: `uniform float skyMode` (0 off, 1 object, 2 cloud), constants `SKY_FOG_NEAR`,
   `SKY_FOG_FAR`, `CLOUD_FOG_TINT 0.25`, `SKY_WRAP 0.55` at the top of the file; `void lighting_set_sky(int mode)`.
3. `src/render/sky.c`: keep the screen gradient; move `SKY_MIDDLE_HEIGHT` to 0.45 so the warm half is larger. Nothing
   else.
4. Check the title scene still looks right (internal shot `title`).

## Level-designer tasks

1. Asset (task A): new `assets/sky/cloud_sea.glb` (keep `sky.blend`, new object `CloudSea`): a wide soft carpet
   140×140 units centered on the origin, puffs merged into a continuous surface, puff height ≤ 2.5 units, **smooth
   shading**, single material white #FAFBFF, under 8 000 vertices, edges fading down (lower puffs) so the border never
   shows. Same file for both worlds (no override).
2. `.sky` edits (task B, after codeur task 1), every file in `levels/` (15 files):
   - keep `cloud_sea` at `y -14` (scale 1.0);
   - at most 2 `cloud_big`, at least 30 units from the center horizontally, `y` between -6 and 2;
   - at most 1 `cloud_medium`, at least 18 units away;
   - no `cloud_small` within 15 units of the center (they are the "rocks" in the screenshots);
   - floating islands at least 25 units away; keep the sun, birds and rainbows;
   - keep the `fog`, `sun`, `strata`, `sky` lines; make sure the last color of `sky` equals `fog` (it does today).
3. Update `04 Direction artistique/Ciel et décor.md` facts for the main conversation (list what changed).

## Done when

- Internal shots of world 1 level 1, world 2 level 3 and the world 1 map: the top of the screen blue, the lower half warm
  (orange/peach for world 1, rose-lilac for world 2), a soft cloud carpet fading into the horizon, no grey cloud sides,
  no island shadow on the clouds, no cloud overlapping the island.
- Title screen unchanged in feel.
- Budget of `toad-pass-2.md` (expect a small gain).

## Decisions taken

- The dome is gone for good (`sky_dome.glb` stays on disk until someone deletes it; it is no longer loaded).
- Gradient split at 45 % of the screen height.
- Cloud tint 25 % toward the fog color; sky fog 18 → 70 units.

## Blockers

None.
