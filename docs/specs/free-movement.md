# Free movement for Sprout

## Goal

Alexy: "on pourrait passer les mouvements du joueur en libre plutot que d'etre bloqué sur cases par cases ca permet
d'etre libre et d'aller ou on veut".

Sprout walks freely (continuous position, 8 directions, smooth turning) on the grid-built diorama, like Captain Toad:
Treasure Tracker: Toad walks anywhere on a block world, stops at ledges, and the world's puzzles (ladders, stairs,
pushable things, switches) stay grid-aligned. "Professional" here means:
- Instant, readable control: holding a key moves at once, releasing stops within a few frames, no sliding feel.
- No snagging: Sprout never catches on a block corner when walking into a 1-wide corridor (lane assist).
- Feet do not skate: walk animation speed follows the real speed; footsteps sound with the stride.
- Puzzles stay exact: a crate still moves exactly one cell, a ladder still climbs to the top, the ice still slides
  cell by cell. The level solver stays valid without change.

## Decision

**Hybrid controller: free walking on flat floors, the existing grid moves for everything else.**

1. **Free walking** on the current floor `y`: continuous `(x, z)` with a velocity, collision against the cells Sprout
   cannot stand in (the same `can_stand` rule as today). Sprout is a square of half-size `WALK_WALL_RADIUS` against walls
   and `WALK_EDGE_RADIUS` against void edges, resolved axis by axis. No jump, no falling: void edges are invisible walls.
2. **Grid actions stay `movement_plan` paths.** When Sprout walks into a face where `movement_plan` returns a special
   move (crate push, ladder up or down, stairs up or down) or a usable crank, and keeps pushing toward it briefly, he
   slides sideways onto the lane of his cell, then the existing scripted path plays (same code as today:
   `advance_move`, `movement_apply`, crate slide and fall).
3. **Ice keeps the grid rules.** Crossing into a cell whose floor is ice starts the existing slide (`movement_plan` from
   the cell he came from, along the crossing axis). Standing on ice, input snaps to one grid axis and each key press
   plays a grid move, exactly like today.

Why the solver stays valid without change: with a square of half-size > 0 resolved axis by axis, the center can only
pass from a standable cell to a 4-adjacent standable cell (it cannot cut a corner between two blocked cells), and from
the center of any standable cell it can reach the center of any 4-adjacent standable cell (lane width
`1 - 2 * WALK_WALL_RADIUS = 0.4 > 0`). So the free-walking graph on non-ice floors equals the grid's flat-step graph, and
every other move is literally `movement_plan`. Two new tests prove it on every level (see Codeur tasks).

Rejected:
- **Fully continuous world (walkable stair ramps, free ladder grab, physics crates).** Closest to Captain Toad, but it
  rewrites `movement.c`, the crate/ice rules and the BFS solver, and pushing a crate half a cell breaks puzzle
  readability. Too large for the gain; stairs and ladders already are short committed moves in Captain Toad too.
- **Grid moves with faster tweening / 8-direction grid.** Does not answer "aller où on veut"; diagonal grid moves would
  also change the solver graph (corner cutting).
- **Circle collider.** Rounds corners nicely but needs a closest-point solve and can squeeze through a diagonal gap
  without care; the axis-separated square plus lane assist gives the same feel with simpler, provable code.
- **Free movement on ice.** Breaks the ice puzzles (the slide axis would be any angle). Ice stays grid.

Cost: at most 2 axes x 9 cell reads per frame, plus at most 4 `movement_plan` calls when blocked. Under 0.01 ms; no
GPU change. Not prototyped: nothing in it is uncertain for performance. The 60 FPS check is the usual fullscreen run.

## Codeur tasks

### 1. `src/world/movement.h` / `movement.c`: the free-walk step (pure, testable, no raylib calls beyond types)

Add, next to the existing tunables style:

```c
#define WALK_WALL_RADIUS 0.30f  /* half-size of Sprout's footprint against solid blocks */
#define WALK_EDGE_RADIUS 0.15f  /* against a void edge: Sprout may stand closer to the drop */
#define WALK_MAX_STEP    0.25f  /* largest delta per call on one axis; the caller substeps */

typedef struct {
    bool blocked[4];      /* per Direction: the move on that axis was clamped this call */
    bool crossed_ice;     /* the center entered a cell whose floor is ice; the rest of the delta was dropped */
    GridPos from;         /* cell the center left when crossed_ice */
    Direction cross_dir;  /* axis of that crossing */
} WalkResult;

/* Moves the center (position.x, position.z) on floor y by (dx, dz), X then Z, against cells Sprout cannot stand in. */
WalkResult movement_walk(const Level *level, int y, Vector3 *position, float dx, float dz);
```

Rules of `movement_walk`:
- Cell of a point: `(int)floorf(p + 0.5f)` (cell centers are at integer coordinates, as today).
- A cell at floor `y` is **free** when `can_stand(level, x, y, z)` (reuse the static function). A non-free cell is a
  **wall** if it is in bounds and not `is_passable` (solid, stairs, crank, prop...), otherwise an **edge** (void, or out
  of bounds, or a passable cell without walkable floor such as a ladder top or a seed cell over void).
- X step: move `position.x += dx`, then for each cell overlapped by the footprint (`[x-r, x+r] x [z-r, z+r]`, where `r`
  is the wall or edge radius depending on the tested cell's kind), if it is not free, clamp `x` back to touch that
  cell's face and set `blocked[EAST or WEST]`. Then the same for Z. Overlap tests use a strict `<` with an epsilon
  `1e-4f` so standing exactly on a face is not "overlap".
- **Lane assist** (no snagging at corridor mouths): if an axis step is blocked while the cell straight ahead of the
  center cell on that axis is free, the blocker is a diagonal cell: move the other coordinate toward the center cell's
  lane (its integer value) by `min(|delta|, distance to lane)`, then retry the blocked step once.
- **Ice crossing**: after each axis step, if the center's cell changed and the new cell's floor is `BLOCK_ICE`, fill
  `crossed_ice`, `from`, `cross_dir` and return without doing the remaining axis. Never two cell changes in one call
  (`WALK_MAX_STEP` < 0.5 guarantees it; assert `fabsf(dx) <= WALK_MAX_STEP && fabsf(dz) <= WALK_MAX_STEP`).
- Invariant (assert in debug): on return the center's cell is free.

### 2. `src/entities/player.c` / `player.h`: the controller

Meaning of fields after the change:
- `x, y, z`: the cell under Sprout's center. Updated every frame during free walking (from `position`), at the end of
  a scripted path as today. All of `game.c` (seed, lotus, entrances, rockets, crank, win) keeps reading them unchanged.
- `moving`: a scripted grid path is playing (stairs, ladder, push, ice step or slide). `player_is_idle` keeps its
  meaning, so free walking counts as idle: the seed triggers as soon as the center enters its cell, lotus are picked as
  the center enters theirs, map entrances light up while walking. Captain Toad does the same.

New fields: `Vector3 velocity` (y unused), `float commit_time`, `int commit_dir` (-1 none), `float step_distance`,
`bool wall_bumped` (one bump per contact). Remove what becomes dead: `buffer_x`, `buffer_y`, `buffer_input()`,
`speed_factor`, `ease_out_factor()`, `just_arrived` and the walked-into hard bump (see Decisions taken).

New tunables at the top of `player.c` (keep `WALK_SPEED 2.5f`, `TURN_SPEED`, `WINDUP_TIME`, `TURN_SPOT_TIME`):

```c
#define WALK_ACCEL        20.0f  /* units/s^2: full speed in 0.125 s */
#define WALK_DECEL        30.0f  /* stop from full speed in about 0.08 s */
#define WALK_TURN_SLOW    0.35f  /* speed factor when facing 90 degrees away from the input, 1 when aligned */
#define WALK_ANIM_MIN     0.15f  /* below this speed the Idle animation plays */
#define WALK_ANIM_RATE_MIN 0.4f  /* walk animation playback never slower than this */
#define STEP_DISTANCE     0.6f   /* one footstep sound and dust puff every 0.6 units walked */
#define FACE_MIN_DOT      0.69f  /* input must point at a face within about 46 degrees (diagonals count) */
#define COMMIT_TIME       0.12f  /* push against a ladder, stairs, crate or crank this long to use it */
#define ALIGN_SPEED       3.0f   /* units/s: sideways glide onto the lane while committing */
#define BUMP_MIN_SPEED    (0.7f * WALK_SPEED)
#define MAX_DT            (1.0f / 30.0f)
```

Per frame, in `player_update` (keep the existing order: turn, squash, fidget, celebrating, bump lock, crank, lean):

1. **Input** (free mode): `ix = right - left`, `iy = up - down` from `settings_key(ACTION_*)`, all four read with
   `IsKeyDown` (opposite keys cancel). World direction from the snapped camera yaw, same basis as
   `movement_input_direction`: `forward = (-cos yaw, -sin yaw)`, `right = (sin yaw, -cos yaw)`; normalize. With the
   default 45 degree camera, a single key walks along a screen axis (world diagonal), like Captain Toad.
2. **Mode**: if `moving` or `crate_moving` or `cranking` or `bump_lock > 0`: no free walking (as today). Else if the
   floor of the center cell is ice: **ice mode**, run the existing `try_start_move` with the input converted to the
   nearest grid axis (`movement_input_direction(yaw, ix, iy)`; keep its tie bias), velocity set to 0. Else **free mode**.
3. **Free mode velocity**: target `= input * WALK_SPEED * turn_factor`, where `turn_factor` lerps from
   `WALK_TURN_SLOW` to 1 with `max(0, dot(facing, input))`. Move `velocity` toward the target by `WALK_ACCEL * dt`
   (or `WALK_DECEL * dt` when the target is zero). Walk start from rest keeps the windup squash (`WINDUP_TIME`, no
   motion during it) and the 3 dust puffs. A reversal from rest (input more than 135 degrees from facing) keeps the
   quick turn in place (`TURN_SPOT_TIME`).
4. **Step**: `dt = min(GetFrameTime(), MAX_DT)`; call `movement_walk(level, y, &position, vx*dt, vz*dt)`, substepping
   if a delta exceeds `WALK_MAX_STEP`. For each blocked axis, zero that velocity component. Update `x, z` from position.
5. **Ice entry**: if `crossed_ice`, plan `movement_plan(level, from.x, y, from.z, cross_dir, &path)` (it is a flat
   step or slide by construction; assert `!path.push`), start it exactly like `try_start_move` does after planning
   (slide thud test, snow puffs, `moving = true`), with `segment_start = position` (the lateral offset closes along
   the first segment), `velocity = 0`.
6. **Facing a grid action**: among the blocked directions `d` with `dot(input, axis(d)) >= FACE_MIN_DOT`, take the one
   with the largest dot (tie: the order N, E, S, W). It is **special** if `movement_plan(level, x, y, z, d, &p)`
   succeeds with `p.push`, or any `p.points[i].climbing`, or `p.end_y != y`; or if `facing_crank(player, level, d)`.
   - Special: `commit_time += dt`, `commit_dir = d`, face `d`, and move the lateral coordinate toward the lane
     (integer value of the cell) at `ALIGN_SPEED` (use `movement_walk` for that move so it stays collision-safe).
     When `commit_time >= COMMIT_TIME` (or immediately when `was_pushing` and `d` is the previous push direction:
     chained pushes do not wait) and the lateral offset is `<= 0.01f`: snap the lateral coordinate, `velocity = 0`,
     then either set `crank_requested = true` (crank) or start the planned path with the existing code of
     `try_start_move` from "if (player->path.push)" on, with `segment_start = position` (Sprout is touching the face,
     0.2 from his cell center: the first segment is shorter, which is fine).
   - Not special (plain wall or edge): `commit_time = 0`. Light bump (`SFX_BUMP` + `ANIM_BUMP` via `start_bump(...,
     false)`) once per contact, only if the speed just before the clamp was `>= BUMP_MIN_SPEED` and the dot is
     `>= 0.9`. Re-arm `wall_bumped` when that direction is no longer blocked.
   - No candidate: `commit_time = 0`, `commit_dir = -1`.
   - `was_pushing` is cleared once Sprout walks freely more than 0.05 units or releases the input.
7. **Facing angle**: in free mode the turn target is `atan2f(input.x, input.z)` in degrees (the model convention:
   south `+z` = 0, east `+x` = 90), through the existing `turn_toward`. `dir` becomes the grid axis nearest to
   `facing_angle` (used by lean, crank and the celebrate code). Scripted paths keep driving `dir` as today.
8. **Animation**: in free mode, `WALK` when speed `>= WALK_ANIM_MIN`, else `IDLE` (the existing 0.2 s crossfade
   handles the blend). Walk playback rate `= max(WALK_ANIM_RATE_MIN, speed / WALK_SPEED)`: pass `dt * rate` to
   `advance_frame` for the walk. Stairs and ladder paths keep today's animation code.
9. **Footsteps by distance**: accumulate the distance walked (free mode and non-slide, non-climb scripted segments);
   each `STEP_DISTANCE`, `sfx_play(SFX_STEP)` (snow variants are already chosen inside `sfx.c`) and
   `dust_spawn(feet, 1)`. Remove the one-shot `SFX_STEP` at the start of a grid move. Reset the accumulator to
   `STEP_DISTANCE * 0.5f` when starting from rest, so the first sound comes after half a stride.
10. **After a scripted path ends** (`advance_move` end block): if the input is still held, start the free velocity at
    `input * WALK_SPEED * 0.6f` so leaving a ladder or stairs does not stutter.
11. **Win**: in the `celebrating` branch, ease `position.x/z` toward the cell center (`1 - expf(-12 * dt)`), so Sprout
    ends on the seed.
12. `player_place`: also reset `velocity`, `commit_time`, `commit_dir = -1`, `step_distance`, `wall_bumped`. Restart,
    map entry, editor return and rocket landing all go through it already.

### 3. `src/world/platform.c`: player cell check

`platform_rotate` must also refuse when a rotated target cell equals the player's cell (`target.x == player.x &&
target.y == player.y && target.z == player.z`). With the commit glide, Sprout's footprint lies inside his own cell when
he turns a crank (`0.2 + 0.3 = 0.5`), so this one cell is enough. This also closes the same hole in the grid rules.
Platforms still never carry Sprout: rotation stays refused when he stands on one (unchanged rule from `contexte.md`).

### 4. No change needed in `game.c`

`collect_under_player`, `player_on_reward`, `entrance_under`, `beside`, `portal_near`, `place_beside`, crank start,
camera follow (`follow_player` lerps to `player.position`, now continuous) and the ice slide loop all keep working
through `x, y, z`, `moving` and `path.slide`. Check them, do not rewrite them.

### 5. Edge cases (rules, not options)

- **Crate pushed into the player**: impossible. A push moves the crate away from Sprout, a slide continues away, a fall
  goes down; Sprout cannot move while `crate_moving` (kept). Assert in `player.c`, after `movement_apply`, that
  `path.crate_to` differs from the player's cell `(x, y, z)`.
- **Standing between cells when a platform moves**: cannot happen while turning a crank (commit glide puts Sprout on
  his lane against the crank, footprint inside his cell). The platform cell he overhangs at most is a neighbour he is
  not standing on: the center cell rule decides, as in the grid.
- **Platform rotating away under a partially overhanging Sprout** (while he stands elsewhere): his center cell is still
  standable; nothing to do.
- **Key held across a level restart or map entry**: `player_place` zeroes velocity; the held key starts walking again
  with the windup, as from rest.
- **Camera rotating while walking**: input uses the snapped target yaw (as today), so the direction changes once per
  45 degree step, not continuously during the spring.
- **Celebrate / rocket / transition**: no free walking when `can_move` is false or `celebrating` (as today).
- **Map**: same controller; entrances and rockets are detected by cell as today.
- **Diagonal into a corner** (both axes blocked, both special): largest dot wins, tie order N, E, S, W.
- **Walking diagonally along a cliff that has a stairs-down or ladder-down**: Sprout commits after `COMMIT_TIME` of
  contact (dot of a diagonal = 0.707 >= `FACE_MIN_DOT`). Wanted: with the default diagonal camera, single keys walk
  world diagonals, and must still use ladders, stairs and crates.

### 6. Tests (`tests/test_movement.c`, no raylib window)

- `test_walk_collision`: on `tests/levels/mechanics_1.txt`, from a cell center, walking 3 units into a wall stops
  with the center `0.5 - WALK_WALL_RADIUS` from the face; into a void edge stops `0.5 - WALK_EDGE_RADIUS` from it;
  `blocked[]` is set on the right direction.
- `test_walk_no_corner_cut`: a small inline level where cell A has walls east and south and a free cell south-east:
  walking diagonally south-east for 2 units never leaves A.
- `test_walk_lane_assist`: in an open floor next to a 1-wide corridor, start offset 0.35 sideways from the corridor
  lane and walk straight: the center enters the corridor.
- `test_walk_graph_matches_grid` (the solver guarantee), for every level of every world and the map: for every free
  non-ice cell and each direction, walking from its center in that direction for 1.0 unit in 0.05 steps ends in the
  neighbour cell iff `can_stand` there (via `movement_plan` returning a flat, non-slide path with that end), and never
  in another cell.
- `test_walk_fuzz`: for every level, 2000 random walks of 200 random 8-direction steps of length <= 0.2 from the start:
  after every call the center cell is free (on `crossed_ice`, put the center at the crossed cell's center and go on).
  Fixed `srand` seed.
- Existing solver, ice and level tests stay untouched and green.

### 7. Check with `tools/play.py`

Extend `hold` to accept several keys at once (`hold z+d 0.6`) so diagonals can be driven; document it in
`tools/README.md`. Then (AZERTY forward is `z`):
- `uv run tools/play.py --level 1 1 "wait 1" "burst walk 10 0.08" "hold z 1.2" "shot diag"` while a parallel `hold`
  walks: Sprout moves smoothly between cells, feet not skating.
- `--level 1 1`: walk into the ladder, it climbs after a short push; shot before and after.
- `--level 1 3`: push the crate into the ravine from an off-lane approach; shot the glide and the push.
- `--level 1 4`: turn the crank from an off-lane approach.
- `--level 2 1`: walk diagonally onto ice: the slide follows one grid axis and ends on a cell center.
- `--map 1`: walk freely to an entrance and enter it.

## Level-designer tasks

None. Reachability is unchanged by construction, every level stays solvable as is. Do not resize corridors.

## Order

1. Codeur: `movement_walk` and its five tests first (`make test` green proves the solver guarantee).
2. Codeur: player controller, platform check, footsteps, `play.py` multi-key hold.
3. Main conversation: verify, then update `contexte.md` ("case par case" becomes free walking with grid actions) and the
   vault notes `02 Mécaniques/Grille et déplacement.md`, `Mecaniques.md`, `Caisses.md`, `Échelles.md`,
   `Escaliers.md`, `Glace.md`, `Manivelle et plateformes.md`, `05 Technique/Tests.md`.

Nothing runs in parallel: one agent.

## Done when

- `make` warning-free, `make test` green including the five new walk tests.
- Fullscreen 1920x1080 on the Intel iGPU: 60 FPS on world 1 level 4 and world 2 level 8 (unchanged from before).
- Holding one key walks a continuous line at 2.5 units/s; two keys walk the diagonal; release stops in under 0.1 s.
- No snag at corridor mouths; Sprout stops at void edges with his body slightly over the drop, never falls.
- Ladders, stairs, crate pushes (single and chained) and cranks work from off-lane approaches after a short push.
- Ice: entering ice from any angle slides along one grid axis; on ice, moves are grid moves exactly as before.
- Seed, lotus, map entrances and rockets trigger when the center enters the cell, while walking.
- Footsteps come once per 0.6 units, not per key press; walk and idle crossfade without a pop.
- Screenshots of section 7 in `tools/out/`.

## Decisions taken

- **Hybrid, not fully continuous**: stairs, ladders, crates and cranks stay committed grid moves after a 0.12 s push;
  ice stays grid. Keeps every puzzle and the solver exact. Revisit if stairs feel too "scripted" (next step would be
  walkable stair ramps, a bigger change).
- **Seed and lotus trigger on center-in-cell while walking** (no need to stop on them). Captain Toad picks things up on
  touch.
- **Walking into a wall gives only a light bump** at near full speed, once per contact; the hard bump (1 s lock) after a
  walked move is removed, since walking into walls is now normal. `ANIM_BUMP_HARD` becomes unused (kept in the model).
- **Void edges are invisible walls** with a smaller margin (0.15) than walls (0.30), so Sprout can stand right at the
  brink.
- **Diagonal pushes count** (`FACE_MIN_DOT 0.69`): needed because the default 45 degree camera makes single keys walk
  world diagonals.
- **Speeds kept**: walk 2.5 units/s as today; acceleration 0.125 s, deceleration 0.08 s (snappy, Toad-like).
- **Footsteps by distance (0.6)** rather than synced to animation contact frames: robust, tunable. The walk clip is 1.72 s
  at 60 fps and its contact frames are unknown; tune `STEP_DISTANCE` by ear if it drifts from the feet.
- **Keyboard only, 8 directions**: there is no gamepad support in the game today. Analog stick (raylib
  `GetGamepadAxisMovement`) plugs into the same input vector later if wanted.
- **No option to go back to cell-by-cell**: one controller to maintain. Git keeps the old one.

## Blockers

None.
