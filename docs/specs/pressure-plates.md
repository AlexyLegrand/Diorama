# Point 6: pressure plates and toggle blocks

## Goal

Alexy approved: more touchable elements, starting with floor switches that toggle something (raise/lower blocks or
bridges). Define rules, edge cases, level characters, and use it in at least one level.

Reference: Captain Toad's switch-driven blocks and bridges; the classic "crate on a button" Sokoban beat. It serves
pillar 2 (manipulating the environment) and combines with the existing crates.

## Decision: rules

- `_` **plate**: a floor plate in an empty cell resting on a walkable block. **Pressed while Sprout stands in its cell
  or a crate is in its cell.** Momentary, not latching: that is what makes the crate useful. Burrs do not press plates.
- `R` **raised toggle block**: solid and walkable at start; lowered (empty) while any plate is pressed.
- `L` **lowered toggle block**: empty at start (drawn as a translucent ghost); raised while any plate is pressed.
- One channel per level: any pressed plate drives every toggle block. (Two channels would need colors; not needed yet.)
- **Never crush, never drop.** A block that wants to rise stays down while its cell is occupied (Sprout, crate, Burr).
  A block that wants to lower stays up while something stands on it (Sprout or a crate in the cell above). It moves as
  soon as the cell clears. This makes the state a pure function of the current positions:
  `solid = wants_solid ? !occupied : loaded`, with `wants_solid = raised_at_start XOR pressed`.
- Sliding on ice across a plate presses it only while Sprout's center is in the plate cell; the solver ignores these
  transient presses (blocks animate with a 0.25 s lag, releasing reverts them). Level rule: do not put a plate in the
  middle of an ice lane.
- Raised toggle blocks are walkable (bridges), support crates, stop ice slides, and occlude in the lighting like ground.

## Codeur tasks

1. `src/world/blocktype.h/.c`: `BLOCK_TOGGLE` (solid, walkable_on). `lighting.c` `occludes()` includes it.
2. `src/world/level.h/.c`: `#define LEVEL_MAX_PLATES 16`, `#define LEVEL_MAX_TOGGLES 32`; `GridPos plates[]`,
   `plate_count`; `GridPos toggles[]`, `bool toggle_raised_at_start[]`, `toggle_count`. `_` → `BLOCK_EMPTY` + plate;
   `R` → `BLOCK_TOGGLE` + toggle(raised); `L` → `BLOCK_EMPTY` + toggle(lowered). Limits exceeded → load error.
3. `src/world/switches.c/.h` (new, pure, no raylib draw): `bool switches_pressed(const Level*, GridPos player)` and
   `bool switches_apply(Level*, GridPos player, const GridPos *extra_occupied, int extra_count)` (returns true if a cell
   changed; `extra_occupied` = Burr cells at runtime, none in the solver).
4. `src/game/game.c`: after `player_update` (and after crate moves), call `switches_apply` with Sprout's current cell
   (rounded position while walking or sliding) and the Burr cells; on a press/release change play `SFX_PLATE_DOWN` /
   `SFX_PLATE_UP`; on a block change start its animation and play `SFX_BLOCK_MOVE`, `camera_shake()` only when a block
   finishes rising. Call it also on level start so the initial state is consistent.
5. `src/render/switch_render.c/.h` (new): plate model `assets/switch/plate.glb` (pressed = 0.05 lower, eased 0.08 s);
   toggle block model `assets/switch/toggle_block.glb`; animation 0.25 s ease-out (rise from 0.6 below, lower into the
   floor and fade); lowered blocks drawn as a ghost at alpha 0.3, scale 0.92, after the opaque pass with depth write off
   (same pattern as `block_render_draw_beam`). Fallbacks: missing plate → flat teal cylinder; missing block → default
   block tinted teal #2FB3A8.
6. `src/world/solver.c`: after building a state's level (crates placed), call `switches_apply(&level, player, NULL, 0)`
   before expanding moves. Nothing else: the rule is pure. CLI JSON: add `"plates"` and `"toggles"` counts to the level
   summary, and per solution step the pressed state (`"pressed": true/false`).
7. `src/core/sfx.c/.h`: `SFX_PLATE_DOWN` `assets/music/world/plate_down.mp3`, `SFX_PLATE_UP` `plate_up.mp3`,
   `SFX_BLOCK_MOVE` `block_move.mp3` (optional files).
8. `src/game/editor.c`: tiles "Plate" `_`, "Toggle block (up)" `R`, "Toggle block (down)" `L` (R key cycles `RL`).
9. Tests (`tests/test_movement.c` calling the solver API, plus `tests/levels/switches.txt`):
   - stepping on a plate lowers `R` and raises `L`; stepping off reverts;
   - a crate pushed onto the plate keeps it pressed after Sprout leaves;
   - `L` stays down while a crate sits in its cell, rises when the crate leaves;
   - `R` stays up while Sprout stands on it, lowers when he leaves;
   - the solver solves a level that needs the crate-on-plate trick and rejects the same level without the crate.

## Level-designer tasks

Assets (task A): style soft low-poly, material colors only, teal #2FB3A8 as the switch color (reads apart from gold,
lotus hue and grass), origin bottom center.
- `assets/switch/plate.glb`: round stone plate 0.8 wide, 0.08 high, teal inlay ring, slight bevel.
- `assets/switch/toggle_block.glb`: 1×1×1 block, stone frame with teal inlay panels on the 4 sides and a teal diamond on
  top, flat top at y = 1.
- Banquise overrides optional (frosted versions), same names.
- Sounds (ElevenLabs, like the other SFX, add to `assets/CREDITS.md`): `plate_down.mp3` (soft stone click, 0.2 s),
  `plate_up.mp3` (lighter click), `block_move.mp3` (short stone slide + thunk, 0.35 s), volumes matched to
  `crate_land.mp3`.

Level (task D): **World 1, level 5 "Interrupteurs"**, after codeur tasks 1-6:
- Introduce (Toad four beats): 1) a plate next to the start raises an `L` bridge while Sprout stands on it, but the
  bridge is needed after he leaves; 2) a crate nearby; 3) push the crate onto the plate, cross; 4) twist: an `R` wall that
  blocks the lotus path needs the plate released (push the crate off, or a second plate puzzle).
- Size within 12×10×12, 4-6 floors, materials and props from point 2, 3 lotus, petals from point 5.
- Add entrance `5` on `levels/world_1/map.txt` on a new pillar reachable from the hub (map solver must reach it), and
  `level_5.sky`.
- Vault note `Niveaux/Monde 1 - Niveau 5.md` (plan, lotus, idea) for the main conversation.

## Done when

- Unit tests above green, `make test` green.
- Internal burst on world 1 level 5 while walking onto the plate: the bridge rises with animation; ghost visible before.
- Budget of `toad-pass-2.md`.

## Decisions taken

- Momentary plates, one channel, characters `_`, `R`, `L`, teal color.
- Blocks wait instead of crushing or dropping things.
- Burrs neither press plates nor get crushed.

## Blockers

None.
