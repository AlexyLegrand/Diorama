# Captain Toad polish pass: menu, World 1, World 2, objects, Sprout

## Goal
Alexy added 13 Captain Toad: Treasure Tracker (CTTT) screenshots to `docs/references/` and asked us to use them to
improve the menu, World 1, World 2, the objects and mechanics, and how Sprout moves.

Sources: I studied every screenshot (`toad_menu.png`, `toad_level_hud.png` and the 11 `.jpg`) and compared them with
our current build (`tools/out/title.png`, `map.png`, `w1.png`, `w2.png`). I did not read the two web links (jeuxvideo.com
wiki, French Wikipedia) because I have no fetch tool. Everything about the game that is not in the screenshots comes
from what I know of CTTT.

### What the references show and we lack (ranked by how much it shows)
1. **The diorama fills the screen.** In CTTT the course takes 60 to 80 % of the screen height, so the camera is close.
   Ours takes about 35 %, with a lot of empty sky (`w1.png`, `w2.png`). This gap shows the most, and it is the cheapest to fix.
2. **Height and density.** CTTT courses are towers and terraces with overhangs, arches and pits, with something
   interesting on every tile (coins, plants, props). Ours are flat 8x8 slabs, 2 or 3 floors high, with empty tiles.
3. **Cliff faces read as earth or rock, not as stacked cubes.** CTTT has horizontal soil strata and a deep brown base,
   and stone bricks on some sides. Our sides show the seam of every cube. The ice top in W2 also reads as a grid of tiles.
4. **Warm, directional light.** Most shots are golden hour (orange or pink sky, long shadows, warm rim light). Our
   sky is pale blue-white everywhere, so W1 and W2 look the same.
5. **Readable, chunky objects** with strong silhouettes and saturated colors: the goal star on top, pink/white
   mushrooms, clean yellow or blue ladders. Our seed, crates and platforms are small and get lost.
6. **Menu**: white pill buttons with a dark red outlined font, a big stacked left column and a large character
   illustration (`toad_menu.png`). We use a dark translucent bar.
7. **HUD**: matches already (portrait, x lives, gem silhouettes). Keep it.

## Decision
One pass split into 5 areas and 3 priority tiers. Every item reuses existing modules. I rejected these:
- **A world-select "book" like CTTT's episode menu**: our world maps with portals are a ✅ decision (applied decisions:
  worlds linked by portals). We keep the maps and make them richer.
- **Screen-space reflections on ice**: too costly on the Intel iGPU. We use a fresnel term toward the sky colors
  instead, nearly free.
- **Real-time GI / SSAO**: we already have per-vertex neighbour AO plus a 2048 shadow map, which is enough at this scale.
- **Undo or hint**: ✅ Q8 and Q15 say no.

Performance budget for the whole pass: **under 1.5 ms of GPU time** in total at 1920x1080 on the target iGPU. Cost of each item:

| Item | Est. cost |
|---|---|
| Camera framing | 0 |
| Strata / seam-hide in block shader | ~0.1 ms (a few ALU per fragment) |
| Ice fresnel + merged top | ~0.1 ms |
| Iris transition | ~0.05 ms, only while it plays |
| Goal light beam (additive quad) | ~0.05 ms |
| Extra dressing from denser levels | ~0.5 ms (existing instanced path) |

The numbers are estimates I did not measure. The codeur must check 60 FPS fullscreen with `show FPS` on after each tier.

---

## Codeur tasks

### Tier 1 (big impact, low cost: do first)

**C1. Camera framing** (`src/core/camera.c`, `orbit_camera_fit`)
- Today the fit uses the bounding sphere radius and clamps it to `DISTANCE_DEFAULT` (12) as a minimum, so small
  levels sit far away. Change it to fit the **occupied bounds** (min/max of non-empty cells, not `LEVEL_MAX`), aiming
  at **70 % of the screen height** for the default pitch, and lower the floor to `DISTANCE_MIN`.
- Put the target fill ratio as a named constant `FRAME_FILL` (0.70) next to the others.
- Edge case: on the map and the title scene, keep the current framing. Pass a flag or call the old fit, to keep the logo and the menu layout.
- Check with `uv run tools/play.py --level 1 2 "wait 2.5" "shot w1"` and `--level 2 3`: the island must cover about 2/3
  of the height without clipping at any of the 8 yaws or 3 pitches. Turn the camera with `key Right` and take shots.

**C2. Cliff faces and seam hiding** (`src/render/lighting.c` shader, `block_render.c`)
- In the block fragment shader, on **side faces** (|normal.y| < 0.5), use **world-space Y** for horizontal strata.
  Mix 2 or 3 bands of the block color (darker, slightly warmer toward the bottom), plus a darker "base" color under
  the lowest floor. Hide the per-cube vertical seam: the noise must use world position, not UVs.
- Top faces keep the grass grain. On W2 ice top faces (`BLOCK_ICE`), use world-XZ noise for big cracks and a fresnel
  term toward the sky's top color, so adjacent ice tiles read as one sheet.
- Add per-world uniforms (strata colors) read from the `.sky` file with a new line
  `strata  r g b  r g b  r g b` (top, middle, base). Default when the line is missing: the current colors.
- Cost: a few ALU per fragment and no extra texture.

**C3. Input buffer** (`src/entities/player.c`, `read_input`)
- `IsKeyDown` only: a quick tap during the end of a step is lost, so walking feels sticky. Store the last pressed
  direction (`IsKeyPressed`) during the final 35 % of a move, or of a slide or climb, and use it when the next move
  starts. Clear it when the level restarts, the game pauses or a menu opens. Name it `INPUT_BUFFER_ZONE` (0.35).
- Test: none in `test_movement.c` (pure input). Check by hand that tapping twice quickly moves two cells.

**C4. Golden seed as the clear goal** (`src/render/` where the seed draws, `game.c` victory)
- The seed is 1.6x bigger on a small pedestal. Add an additive vertical light beam (one camera-facing quad, soft gradient,
  world gold color) visible from anywhere in the level, like the CTTT star on its tower. The beam fades when Sprout
  is 1 cell away.
- Victory: hitstop for 0.08 s, then a camera push-in (exists) plus the seed spinning up into Sprout's hands, and a
  big "Bravo !" / "Clear!" stamp that scales from 1.6 to 1.0 with overshoot. Add it to `i18n.c` (FR/EN).

### Tier 2 (menu and feel)

**C5. Menu look** (`src/ui/ui.c`, `game_menu.c`, `settings_menu.c`)
- Buttons become **pills**: off-white fill (#F7F3EA), 3 px dark outline (#3A2A20), a soft drop shadow 4 px down, and
  Lilita One text in dark red (#B3262E). The selected button gets the world color fill with white text, and scales
  1.0 → 1.08 with spring overshoot (critically damped, about 0.15 s). Hover and select use the same code path.
- Title screen: a **vertical** column on the left third (CTTT layout), with the island and logo shifted right. Keep
  `TITLE_MENU_ANCHOR` and add `MENU_ANCHOR_LEFT`. Rejected: keeping the horizontal bar, because it covers the island.
- Pause: dim the 3D scene to 50 % and show the level title, the 3 lotus icons (collected state), then Resume / Restart /
  Settings / Back to map. Reuse the HUD lotus drawing.
- Settings: same pills, sliders get a round knob in the world color.

**C6. Iris transition** (`game.c`, `game_fade` users)
- Replace the black fade plus "Chargement..." with a **circle iris** closing on Sprout's screen position (or the
  screen center on the title screen), then opening on the new scene. Draw the iris as 4 black rectangles plus a
  `DrawRing` around the hole. No shader is needed. Load the next scene while the screen is fully black, as today.
  Keep the music fade tied to the same 0..1 value.
- Keep the loading text only if a load takes more than 0.5 s (rare).

**C7. Sprout feel** (`player.c`)
- **Anticipation**: a squash to 0.92 for 0.05 s before each walk starts (not when chaining moves from the buffer).
- **Idle variants**: after 6 s still, play a look-around (rotate the head bone or the whole model ±25°), then return to idle.
  Only a few lines if done procedurally. Name it `IDLE_FIDGET_DELAY`.
- **Turn on the spot**: when the input is opposite to the facing, do a quick 0.1 s turn before moving (no step).
- **Ladder top**: a small hop (0.15 units) when stepping off the top.
- **Footstep dust only on grass or snow**, not on ice (on ice, a light sparkle). Cost: nothing new.
- `sprout_v2.glb` exists and is not used: the level-designer must confirm whether it replaces `sprout.glb` (see L5).
  Do not switch models in code until then.

**C8. Camera juice** (`camera.c`)
- Turning the camera keeps the 45° steps but uses a spring with a little overshoot (3 %) instead of the plain exponential.
- A 0.15 s screen shake (amplitude 0.04) when a crate lands after a fall or a platform finishes rotating.
  Turn it off through a setting **"Secousses de caméra / Camera shake"** (i18n, saved in `settings.dat`).

### Tier 3 (objects)

**C9. Object readability** (`block_render.c`, `crank.c`, `player.c`)
- Crate: squash to 0.85 and bounce back when it lands after a fall, with dust (reuse the dust module).
- Crank: a slow pulse highlight (rim light boosted 30 %) while Sprout stands next to it and it can turn.
- Platforms: draw the **real model** `assets/blocks/platform.glb` when it exists (fallback: today's block). Add a
  0.1 s "settle" bounce at the end of the rotation.
- Lotus: a small upward sparkle every 2 s, so a lotus hidden behind a wall shows from the side.

### Tests and checks for every codeur task
- `make` with no warnings, and `make test` green (no rule changes in this pass, so the solver results must not change).
- The `--level` screenshots before and after for W1 L2, W2 L3 and the title, at the same camera settings.
- 60 FPS at 1920x1080 fullscreen on the target machine, with the FPS counter on, on the densest level (W2 L8).

---

## Level-designer tasks

**L1. Rebuild World 1 with height (12x10x12)** (`levels/world_1/level_1..4.txt` + `.sky`)
- Same mechanic per level and same order (ladders, stairs, crate, crank). Each level becomes a **vertical diorama**:
  at least 4 floors, one tower or terrace stack, one overhang or arch the camera must turn to see under, and the seed
  on the highest or most remote point, visible from the start (the CTTT rule).
- Hide at least 1 of the 3 lotus behind geometry, so it is only visible after a camera turn.
- Density: no more than 25 % of the walkable tiles left empty of dressing or purpose.
- The `.sky` goes to **golden hour**: a warm orange-pink sky, the sun low and on the left, and a stronger rim light. Add
  the `strata` line, warm browns: top #6B4A2B, middle #5A3B22, base #3E2716.
- Run `make test` (the solver checks the seed, every lotus and every map entrance).

**L2. Rebuild World 2 levels with height** (`levels/world_2/level_1..8.txt`)
- Keep the progression of `world-2-ice.md`, but every level from L3 on uses 3 or more floors with ice on several
  floors. Add frozen cliffs, and icicle props under overhangs (see L4).
- `.sky`: pink-lilac dusk (like CTTT's snow courses at sunset) rather than pale blue, so W2 looks different from W1 at
  a glance. Strata: #DDEBF5 top (snow), #9FB8CC middle (ice rock), #5E7487 base.

**L3. World maps** (`levels/world_*/map.txt`)
- Each entrance sits on its own small raised pedestal, with a path between entrances (stairs and ladders), not on a flat
  slab. The next open entrance should be the highest point the player can reach.

**L4. Assets** (Blender, `.glb` exported with `tools/`)
- `assets/blocks/platform.glb`: a wooden platform with a metal frame and a visible pivot hub, 1x1 cell for each
  part, warm wood (#B07A45) and gray metal. This replaces the placeholder, which is drawn today as a plain block.
- `assets/worlds/world_2/icicles.glb`: 3 icicles hanging from a cell's underside, about 0.5 units long, pale cyan.
- `assets/reward/golden_seed.glb`: check that it reads well at 1.6x. Thicken the silhouette if needed. Add a pedestal
  `assets/reward/seed_pedestal.glb` (stone, 0.8 wide, 0.2 high).
- `assets/rocket/rocket.glb`: re-export it (listed as pending in `contexte.md`, plan step 4).

**L5. Sprout model**
- Decide between `sprout_v2.glb` and `sprout.glb`. Every animation the code uses must exist with the same names:
  walk, climb, push, crank, victory, idle, rocket. If v2 is the target, rename it to `sprout.glb` (v1 is already kept
  as a backup) and tell the codeur.

### Placeholders found
- Platforms: no model, drawn as a plain block (L4).
- Rocket: needs re-exporting (L4).
- Sprout: v2 exists and is not used (L5).
- W2 has no crate, ladder or crank model of its own: they fall back to the Prairie ones (acceptable, low priority).
- The title island shows the snowy world blocks once W2 is unlocked (`title.png`). This is fine if it is intended
  (current world), otherwise it is a small bug to check.

---

## Order
1. **In parallel**: C1 + C2 + C3 (codeur) | L5 + L4 platform model (level-designer).
2. Then C4 (needs the L4 seed and pedestal), and L1 (needs C1 to judge the framing, and C2 for the `strata` line).
3. Then C5 + C6 + C7 + C8 (codeur) | L2 + L3 (level-designer).
4. Last: C9 (needs `platform.glb`), then a final FPS check on the densest levels.

## Done when
- `make` builds with no warnings, and `make test` is green, with the solver passing every rebuilt level, lotus and map entrance.
- `w1.png` / `w2.png`: the island covers 60 to 75 % of the screen height, and no cube seams show on the cliff faces.
- A W1 screenshot and a W2 screenshot side by side show different light (warm orange vs. pink-lilac).
- The title screen has a left vertical column of pill buttons, the pause shows the lotus state, and transitions are an iris.
- Tapping a direction twice quickly moves two cells. The seed beam is visible from the level start.
- Each W1 level is at least 4 floors high, each W2 level from L3 is at least 3, and every level has at least 1 lotus hidden behind geometry.
- 60 FPS at 1920x1080 fullscreen on the Intel iGPU, on W1 L4 and W2 L8.
- Every new text (Clear stamp, camera shake setting, pause labels) is in `i18n.c` in FR and EN.

## Decisions taken (for Alexy to revisit after testing)
- Frame fill at 70 %: some players may want more air around the island. One constant to change.
- Golden-hour W1 and dusk W2: both move away from the current pale sky.
- Pill menu, left column on the title screen: replaces the horizontal bar we had just built.
- Iris instead of fade to black.
- Light beam over the seed: helps readability but may feel too much like a guide (Q15 said no hint). It shows only the goal, not the path.
- Camera shake on by default, with a setting to turn it off.
- Rebuilding the W1 and W2 levels with more height: the current layouts will be replaced, keeping their mechanics and ideas.
- I did not read the web links. The reference is the screenshots plus my knowledge of CTTT.

## Blockers
None.
