# World 2: Ice

## Goal
Step 4 of the plan: World 2 on the ice theme, with its own mechanic (Q4 ✅), 8 levels (Q7 ✅) of 3 lotus each,
harder than World 1 but never frustrating (Q3 ✅, no undo Q8 ✅, no hint Q15 ✅: R restarts).

"Professional" reference: Captain Toad's snow/ice courses (Snowball Slopes) for the look and calm tone, and the
ice-floor puzzles of Pokemon gyms / *Ice Pick Lodge*-style sliding puzzles for the mechanic: one simple, fully
predictable rule that the player reads on the board before moving. Ice must read as ice at a glance (glossy,
pale cyan, catching the sun), and a slide must *feel* like a slide (constant speed, no walk cycle, a hiss, a soft
thump at the stop).

## Decision

### 1. Mechanic: ice floor, exact rules
New block `BLOCK_ICE`, level character **`i`** (free; `I` stays ivy). Solid, `walkable_on = true`, same shape as a
ground block. It is never a platform: rotating platforms stay `p`, so "ice on a turning platform" cannot happen.

Player:
1. A **flat** step (`plan_flat`) whose destination stands on ice continues in the same direction, one cell at a
   time, while the next cell is a valid flat stand (`can_stand`). It stops on the first cell where:
   the next cell is blocked (wall, crate, prop, crank, out of bounds), **or** the next cell has no floor (Sprout
   stops at the edge, he never falls: relaxed audience, no life lost), **or** the current cell's floor is not
   ice (sliding off ice onto ground stops on that first ground cell), **or** the current cell holds the golden
   seed (`BLOCK_STAR`: the slide stops on it and the level is won).
2. Stairs and ladders never start mid-slide: the slide only chains flat cells. Moving off ice onto stairs or a
   ladder works as today (the first step is a normal stairs/ladder move, not a slide).
3. Standing on a crate that sits on ice: no slide (the floor is the crate).
4. Lotus are collected on every cell crossed during the slide.

Crates:
5. After a push, if the crate's floor is ice, the crate slides on until the next cell is not `BLOCK_EMPTY`
   (wall, other crate, Sprout, star, prop) or the crate leaves the ice (stops on the first non-ice floor).
6. If the next cell has **no floor**, the crate slides off and falls (existing fall code) and stops where it
   lands, even on ice. Rule for players to remember: "Sprout stops at edges, crates fall off". This gives the
   "slide a crate into a gap to make a bridge" puzzles.
7. Sprout stays where a normal push leaves him (on the crate's old cell); he does not follow the crate.

Rejected: Sprout falling off edges (needs death/respawn, punishing for this audience); slide that keeps going onto
ground for N cells (unreadable); ice under platforms (state explosion for the solver, no puzzle gain).

### 2. Movement data, solver for free
The slide lives in `movement_plan()` / `movement_apply()`. The test solver already explores states through these
two functions (`tests/test_movement.c`, `solve()`), so every level is verified with ice with no solver change.
`PATH_MAX_POINTS` stays 4: a slide is the straight segment from the first step to `end_*`, flagged `path->slide`.
For crates, `crate_side` becomes "end of horizontal motion" and `crate_to` the landing cell (identical to today
when there is no ice).

### 3. Per-world assets (Q12 ✅)
Layout: **`assets/worlds/<world dir>/<same file name as the default>`**, e.g. `assets/worlds/world_2/block.glb`,
where `<world dir>` is the folder name from `levels/worlds.txt`. Missing file: the default (Prairie) path is used.
World 1 needs no folder. One helper, no index file:
`const char *asset_for_world(const char *world_dir, const char *default_path)` → returns
`assets/worlds/<dir>/<basename(default_path)>` if `FileExists`, else `default_path` (static buffer; callers
copy before the next call or load immediately). Reloaded in `load_world()` during the existing loading fade.
Cost: a few glb loads at a world change, about 50-150 ms behind the black fade; zero per frame.

Scope of the swap: blocks (`block.glb`, `stairs.glb`, `ladder.glb`, `crate_big.glb`), the new `ice.glb`,
dressing (`grass_fringe.glb`, `grass_tuft.glb`), vegetation models, backdrop models (`cloud_*`, `floating_island`).
Sprout, lotus, seed, crank, rocket stay global.

### 4. Ice look (all inside the existing lighting shader)
- **Specular + fresnel**, gated by a new uniform `float gloss` (0 for everything, set to 1 around the ice-block
  draw calls only). Blinn-Phong highlight from `toLight` with a high exponent (~64) and a fresnel term
  `pow(1 - dot(n, v), 4)` that mixes toward the existing `SKY` constant: a fake sky reflection. Cost: ~10 ALU ops
  on ice fragments only, unmeasurable on the iGPU (<0.1 ms at 1080p, estimate, measure in Done-when).
  The bloom pass already in postfx makes the highlight sparkle for free.
- **Rejected: real planar reflections** (second scene render into a render texture: roughly doubles the 3D draw
  cost, puts 60 FPS at risk on the Intel iGPU, and the top-down camera rarely sees a reflection angle).
  **Rejected: cubemap/env map** (needs a skybox capture pipeline for a gain the fresnel trick already gives).
- **Snow, frost**: pure asset work. World 2 `block.glb` is a snow-capped block (white top, cold grey-blue rock
  sides), `grass_fringe.glb` becomes a snow-drift fringe, `grass_tuft.glb` a small snow lump or frosted tuft.
  The dressing code already places them; zero code.
- **Snowfall**: a few slow flakes reuse the `dust.c` pattern (CPU particles, one batched draw). Enabled by a new
  `.sky` line `snowfall <count>` (default off, max 200). Cost estimate: 200 billboards, one draw call, <0.2 ms.
- **Cold palette per world**: fog color and sun tint are constants today (`fogColor` uniform exists; `SUN` is a
  shader const). Add `.sky` lines `fog r g b` and `sun r g b` (optional, defaults = current values) so World 2 gets
  a pale blue haze and a whiter sun. Turn `SUN` into a uniform. Cost: none.

### 5. Slide feel
- Sprout: constant speed `SLIDE_SPEED` (start at 6 cells/s), walk animation frozen on a neutral frame, slight
  backward lean (existing `lean`), white ice puffs with `dust_spawn` at start and stop, `SFX_BUMP`-like thud at the
  stop when it is a wall (not when ice simply ends).
- Crate: same speed, `SFX_CRATE_LAND` at the stop or landing.
- New sounds: `SFX_ICE_SLIDE` as a loop through the existing `sfx_loop()` (fades in/out), file
  `assets/music/world/ice_slide.wav`; step sounds on ice: `assets/music/player/step_ice_%d.mp3` if present,
  else the normal steps.
- Music: unchanged (the 2-track decision stands).

### 6. Difficulty curve (8 levels: introduce, develop, twist, combine)
| # | Role | Content |
|---|---|---|
| 1 | Introduce | One ice lake, one safe slide to the seed. Lotus show "you stop at walls". |
| 2 | Introduce | Edges: Sprout stops at the brink. Pick the stop point with a rock. |
| 3 | Develop | Small slide maze (Pokemon gym), 2-3 slides in a row, lotus off the obvious line. |
| 4 | Develop | Crates on ice: push one to make a stopper for Sprout. |
| 5 | Twist | Crates fall off edges: slide a crate into a gap to bridge it. |
| 6 | Combine | Ice + ladders / stairs across 2-3 heights. |
| 7 | Combine | Ice + crank platform: rotate a platform to make a wall at the end of a slide. |
| 8 | Finale | Larger island (up to 12x10x12), everything above, 3 well-hidden lotus. |
Difficulty target: World 1 level 5-6 effort at level 3, about twice the solver path length by level 8; every level
readable from the default camera plus one rotation.

## Codeur tasks
1. **Per-world assets** (`src/render/` new `asset_path.c/.h` or inside an existing core file):
   `asset_for_world()` as above. `block_render_load`, `dressing_load`, `vegetation_load`, `backdrop_assets_load`
   take `const char *world_dir`; add matching `*_unload` calls and call unload+load from `load_world()` in
   `src/game/game.c` only when the world actually changes. Keep the title screen on World 1 assets.
2. **Ice block**: `BLOCK_ICE` in `blocktype.h/.c` (solid, walkable), `'i'` in `level.c`, ice model path
   `assets/blocks/ice.glb` in `BLOCK_MODEL_PATHS` (fallback: draw `block.glb` tinted `(200,235,255)` if the glb is
   missing, so code can land before the asset). Occupancy/AO and shadow treat it as solid like ground.
   Editor palette (`src/game/editor.c`): add `{ 'i', "Ice", ... }`. Level save/export writes `i`.
3. **Slide rules** in `src/world/movement.c` exactly as Decision 1; add `bool slide` to `MovePath`.
   Edge cases to cover: slide stopping on the seed, slide into a lotus row, slide ending against a crate, slide off
   ice onto ground, crate sliding into a crate, crate sliding into Sprout's cell (impossible: Sprout is behind,
   but assert), crate sliding off an edge onto ice below (stops), crate pushed from ground onto ice (slides).
4. **Animation** in `src/entities/player.c`: segment duration = distance / `SLIDE_SPEED` for slides (player and
   crate), frozen anim, lean, puffs. `collect_under_player()` must catch every crossed cell (check it uses the
   interpolated position; otherwise iterate the crossed cells at path end).
5. **Look**: `gloss` uniform + spec/fresnel in `lighting.c`; draw ice blocks after setting `gloss=1`, reset to 0.
   `SUN` to uniform; `.sky` parser lines `fog`, `sun`, `snowfall` (`backdrop.c`); snowfall module modeled on
   `dust.c`.
6. **Sound**: `SFX_ICE_SLIDE` loop and optional ice steps in `src/core/sfx.c`.
7. **Worlds file**: rename in `levels/worlds.txt` is level-designer work; i18n not needed for the name (it lives in
   worlds.txt), but any new HUD/menu text goes in `src/core/i18n.c`.
8. **Tests** (`tests/test_movement.c`): unit tests on small inline levels for each rule of Decision 1 (stop at
   wall, stop at edge, stop off ice, stop on seed, crate stops at crate, crate falls off edge, push from ground onto
   ice). Delete `test_world_2_level_1/2/3` (the Ravines drafts go away). `test_every_level_is_solvable` keeps
   covering world 2 automatically; confirm `SOLVER_MAX_STATES` is enough for a 12x10x12 level with 3 crates
   (raise it if the assert fires).
9. Check: `uv run tools/play.py --level 2 1 "wait 2" "shot ice"` and a slide sequence, compare with World 1 shots.

Performance budget: total added GPU cost < 0.5 ms at 1920x1080 on the Intel iGPU; zero allocations per frame.

## Level-designer tasks
Call 1 (draft in the vault, no repo files): `Niveaux/Monde 2 - Niveau N.md` for the 8 levels following the table
in Decision 6, plus the world map plan and the asset list below, for Alexy to validate.

Call 2 (after validation):
- **Levels**: replace `levels/world_2/` (map + `level_1..8.txt` + `.sky`), 3 `o` per level, max 12x10x12,
  ice char `i`. `.sky`: cold sky, `fog` pale blue (~`0.85 0.92 1.0`), `sun` near white, `snowfall 120` on most
  levels (not all: keep some clear for readability). Rename in `worlds.txt` to the name Alexy picks. Every level
  must pass `make test`.
- **Assets** (Blender, same scale/origin as the World 1 files, low-poly rounded, pastel):
  - `assets/blocks/ice.glb`: translucent-looking pale cyan block (`#BFE8FF` top, `#8CCBEA` sides), a few
    lighter crack lines, slightly rounded edges. Global (usable in any world).
  - `assets/worlds/world_2/block.glb`: snow-capped block (white `#F4F8FF` cap that drips over the edge like the
    grass does, rock sides cool grey-blue `#8E9BB0`).
  - `assets/worlds/world_2/grass_fringe.glb` (snow drift fringe), `grass_tuft.glb` (snow lump),
    pine trees with snow (`P` model name as in World 1), `crate_big.glb` with a frosted top (optional),
    `floating_island.glb` snowy, `cloud_*` unchanged.
  - Sounds via a script in `tools/` like `make_chime.py`: `assets/music/world/ice_slide.wav` (soft loopable hiss,
    ~1 s, seamless), optional `assets/music/player/step_ice_1..3.mp3` (crunchy snow steps).
- Update vault notes: `03 Mondes/`, `Mecaniques.md`, `02 Mécaniques/Glace.md` (new), `04 Direction artistique/`.

## Order
1. In parallel: codeur tasks 1-3 + 8 (rules and tests, testable without assets) | level-designer call 1 (drafts).
2. Alexy validates the drafts and answers the questions below.
3. In parallel: codeur tasks 4-6 | level-designer call 2 (assets first, then levels).
4. Final pass: screenshots, FPS check, vault sync.

## Done when
- `make` warning-free, `make test` green, including the new ice unit tests and the 8 World 2 levels (seed, all
  lotus, all map entrances reached by the solver).
- 60 FPS fullscreen 1920x1080 on the target iGPU in World 2 level 8 with snowfall, shadows and postfx on; frame
  time no more than 0.5 ms above World 1 level 5.
- Screenshots: World 2 level 1 shows glossy ice with a visible highlight, snow blocks, snow fringes, blue haze;
  World 1 screenshots unchanged pixel-for-pixel apart from noise (fallback works).
- A slide plays at constant speed with the hiss loop and stops with a thud at walls.

## Questions for Alexy
1. **World name** (worlds.txt). Recommendation: "Banquise|Ice Floe" (alternatives: "Glacier|Glacier",
   "Pics gelés|Frozen Peaks").
2. **Falling off edges**: Sprout stops at edges, crates fall off. Recommendation: yes, as specified (a fall would
   need a life/respawn system for a relaxed audience).
3. **Old Ravines drafts**: delete them and recycle only the crate/crank ideas into levels 4 and 7.
   Recommendation: yes (Q11 said nothing concrete exists).
4. **Snowfall**: on by default in World 2, with a setting to turn it off? Recommendation: on, no new setting
   (it is light and slow; shadows/postfx settings already cover low-end machines).
5. **Per-world music**: the 2-track decision stands; recommendation: keep it, give World 2 its identity through
   ambience (slide hiss, snow steps) instead of a new track.
6. **Asset layout**: `assets/worlds/<world dir>/` with the default file names and Prairie fallback, as you
   proposed. Recommendation: confirm (it fits Q12 ✅ "one folder per world").

## Answers from Alexy
1. World name: "Banquise|Ice Floe".
2. Sprout stops at edges; crates fall off.
3. Delete the Ravines drafts; recycle only the crate/crank ideas into levels 4 and 7.
4. Snowfall on by default in World 2, no setting.
5. Keep the 2 music tracks: World 2 gets its identity from the slide sounds and snow footsteps.
6. Asset layout `assets/worlds/<world dir>/` with Prairie fallback: confirmed.
