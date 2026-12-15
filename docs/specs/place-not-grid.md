# Point 2: levels read as a place, not a grid of cubes

## Goal

Alexy approved: grid lines are visible on every tile top, one material per world, the island base is one block thick (the
strata barely show), few props. Want: hide the grid lines, 2-3 extra block materials per world as new level characters,
a thick stratified cut base under each island (Toad style), edge props (fences, pillars, signs, vines). Apply them to the
existing levels of worlds 1 and 2 without changing their solutions.

Reference: `v0Vl2y-…jpg` (wood fences, sign, stone wall, brick column, thick dirt base), `Captain-Toad-…-Switch.jpg`
(continuous grass, layered earth cut), `captain-toad-treasure-t-…jpg` (earth cut under the island).

## Decision

1. **Seamless tops in the shader, models unchanged.** The lines come from the bevel of each block's grass cap
   (`block.glb`, cap overhangs to ±0.52): neighbors make a V groove shaded darker. In the fragment shader, a top-ish
   fragment (`normal.y > 0.3`, local height in its cell > 0.7) whose dominant horizontal normal points to a neighbor cell
   that is solid with air above it gets `normal = (0,1,0)`. Grass grain is already world-space, so the groove disappears;
   outer edges keep their bevel and the grass fringe. Cost: 2 `texelFetch` on top fragments only, negligible.
   Rejected: remodeling every block with flat tops (asset churn in two worlds for the same result), a per-cell tint
   (keeps a checkerboard feel).
2. **Materials are a per-cell render variant, not new block types.** `Level` gains
   `unsigned char material[H][W][D]` (0 = default ground). Characters: `S` stone, `W` wood planks, `K` brick. The cell
   stays `BLOCK_GROUND`, so movement, crates, lighting occupancy and the solver are untouched by construction (the
   solver cannot change). A separate array rather than a field in `Cell`, because the solver copies `Level` per state and
   ground never moves. Per world by file override (Q12 ✅): Prairie stone/wood/brick; Banquise frosted rock, snowy cabin
   logs, packed-snow igloo bricks, same file names in `assets/worlds/world_2/`.
3. **Thick island base, generated mesh.** At level load, build one `Mesh` under every column whose `y = 0` cell is ground
   or ice: outer side faces only (where the neighbor column has no base) from `y = -0.5` down to `-0.5 - BASE_DEPTH`
   (`BASE_DEPTH 2.5`), plus the bottom face. Drawn with the lighting shader in cliff mode, so the strata colors of the
   `.sky` apply. In the shader, `solidAt` for `y < 0` returns the `y = 0` value of the column: the strata run count then
   continues down the base, and with the existing 4-cell loop the deepest part saturates to `strataBase`. Result: three
   visible bands under every island, like Toad. Under 2 k triangles, one draw call.
4. **Edge props as decor characters**, reusing the vegetation decor table:
   - `=` fence: non-blocking (cell stays empty, Sprout walks in it). Drawn on each side whose neighbor at the same `y` is
     not solid **and** whose neighbor below (`y - 1`) is empty or outside the level (a real drop). So it never covers a
     ladder top or a stair. Sprout already cannot walk off edges; the fence explains why.
   - `!` signpost: blocking (`BLOCK_PROP`, like trees), faces the first side (south, east, north, west) whose neighbor is
     standable.
   - `H` pillar: blocking (`BLOCK_PROP`). Prairie: mossy stone column. Banquise override: a snowman (original design).
   - Vines and ivy already exist (`V`, `I`): the level-designer uses them more.

## Codeur tasks

1. `src/world/level.h/.c`: `material` array; `S`, `W`, `K` parse to `BLOCK_GROUND` with material 1, 2, 3; `=`, `!`, `H`
   added to `VEGETATION_CHARS` (`VEG_FENCE` cell `BLOCK_EMPTY`, `VEG_SIGN` and `VEG_PILLAR` cell `BLOCK_PROP`).
   `level_draw` passes the material to the block renderer.
2. `src/render/block_render.c`: load `assets/blocks/block_stone.glb`, `block_wood.glb`, `block_brick.glb` through
   `asset_for_world`; missing file → draw the default block. Material blocks use `lighting_set_detail(true)` (grain, no
   dirt strata); default ground keeps `lighting_set_cliff`. Change `draw_block` to take the material (default 0 for
   every non-ground caller).
3. `src/render/dressing.c`: fringe and tufts only on material 0; icicles on all ground materials; icicles of `y = 0`
   blocks move to the bottom edge of the base (same chance and hash).
4. `src/render/vegetation.c`: paths `assets/props/fence.glb`, `sign.glb`, `pillar.glb`; no shadow disc for the fence; the
   fence uses the side rule above (offset 0.46 from the cell center toward the side, rotated per side); the sign uses its
   facing rule.
5. `src/render/island_base.c/.h` (new): `island_base_build(const Level*)` (call it in `start_level` and after the editor
   returns), `island_base_draw()` (in `draw_world`, not in the shadow pass), `island_base_unload()`. Constant
   `BASE_DEPTH 2.5f` at the top. Rebuild when the level changes size in the editor.
6. `src/render/lighting.c`: the seamless-top rule (decision 1) and `solidAt` extension below `y = 0` (decision 3); check
   that `ambientOcclusion` is unaffected for faces above the floor.
7. `src/game/game.c`: overview framing includes the base (`min.y -= BASE_DEPTH`), used by point 1.
8. `src/game/editor.c`: tiles "Stone" `S`, "Wood" `W`, "Brick" `K`, "Fence" `=`, "Sign" `!`, "Pillar" `H`.
9. `src/world/solver.c`: no logic change. Add `material` nowhere. CLI JSON unchanged.
10. Tests: `level_parse` of a small grid with `S W K = ! H` gives the right types, materials and decor;
    `= ` cells are standable, `!`/`H` are not.

Performance: material models are drawn instead of the default model, not in addition; base +1 draw; tops +2 texel reads.

## Level-designer tasks

Assets (task A, any time). Style: soft low-poly like `block.glb`, material colors only (no textures), origin at the
bottom center, 1×1×1 footprint `x, z ∈ [-0.5, 0.5]`, `y ∈ [0, 1]`, **flat top exactly at y = 1 up to the edges** (the
blocks tile seamlessly), under 800 vertices each. Export with `tools/export_glb.sh`, check with `tools/glb_info.py` and
`tests/check_glb_origin.py`. Sources in `assets/blocks/materials.blend` and `assets/props/props.blend` (+ world 2
`.blend` in `assets/worlds/world_2/`).

| File | Prairie | Banquise override (`assets/worlds/world_2/…`) |
|---|---|---|
| `assets/blocks/block_stone.glb` | grey cobble slabs on top (#9A968E, joints #77736C), a few moss patches #5E8C3A | blue-grey rock #7F93A8 with a snow dusting on top #EEF4FA |
| `assets/blocks/block_wood.glb` | plank deck top (#B07A45 / #8A5A30 alternating), log ends on the sides | dark cabin logs #6B4A33, snow line on top |
| `assets/blocks/block_brick.glb` | terracotta bricks #C0603A, cream mortar #E8D9B8 | packed-snow bricks #DCEAF5, blue joints #A9C3DA (igloo) |
| `assets/props/fence.glb` | wooden picket segment, `x ∈ [-0.5, 0.5]`, 0.38 high, 0.08 thick, centered on `z = 0` | same with snow caps |
| `assets/props/sign.glb` | post + board, 0.8 high, board faces +Z, painted leaf arrow (no text) | snowy board |
| `assets/props/pillar.glb` | mossy stone column, 0.6 wide, 0.9 high | snowman 0.85 high, coal eyes, scarf #C84B4B |

Levels (task C, after codeur tasks 1-4). For each of the 12 levels and both maps:
- Swap some `#` for `S`, `W` or `K` where it tells a story: wood on bridges and walkways, stone on paths, plazas and
  stair landings, brick on towers and walls. At least one accent area per level, never more than a third of the tiles.
  Materials are visual only: the solution cannot change.
- Fences `=` along 30-50 % of the exposed edges of main walkways. **Never** on an edge where a crate is meant to fall or
  slide off, nor where the player must look over to understand the puzzle.
- 2-4 signs/pillars per level on cells off every path (`make test` proves it: a prop on a needed cell breaks the solver).
- More vines `V` on tall cliff faces.
- Run `make test` after every level. Update the level notes in the vault (`Niveaux/…`) with the new look.

## Done when

- Close-up shot of world 1 level 1 floor: no grid lines on grass tops; outer edges still beveled.
- World 1 level 3 and world 2 level 8 shots show a thick base with three bands.
- Every level has materials and props; `make test` green; budget of `toad-pass-2.md`.

## Decisions taken

- Characters `S`, `W`, `K`, `=`, `!`, `H` (case-sensitive, distinct from `s`, `w`, `k`).
- `BASE_DEPTH 2.5`, straight sides and flat bottom (Toad cut), not a rocky taper.
- Fences do not block walking; snowman as the Banquise pillar.
- Materials use grain, not the dirt strata, on their sides.

## Blockers

None.
