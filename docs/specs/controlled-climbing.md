# Controlled climbing: ladders and stairs under the player's input

## Goal

Alexy, after playtesting (verbatim): "L'animation quand on monte à l'échelle, sprout est loin de l'échelle et si je
monte alors je vais tout en haut je peux pas reguler ma monter ou ma descente. Deuxièmement quand je prend les
escaliers je monte aussi tout en haut ou tout en bas je peux pas la gerer".

Three changes:
1. **Ladder grip**: while climbing, Sprout's hands must be on the rungs, not a quarter cell away.
2. **Ladder control**: hold the key to climb, release to hang still on the ladder, reverse to climb back down.
3. **Stairs control**: same for stairs: walk up or down under the input, stop midway, turn back.

Reference: Captain Toad: Treasure Tracker. Toad grabs a ladder, climbs only while the stick is held, hangs still when
it is released, and goes back down when the stick is reversed; stairs are walked like any floor. Getting on and off
the top of a ladder is a short canned move (step over the top, or turn and grab it). "Professional" here means: the
character moves exactly as long as the key is held, stops within a couple of frames, reverses without a hitch, the
climb animation and ladder sound follow the real motion (frozen when hanging still), and the hands touch the rungs.

## Decision

**Keep `movement_plan` paths as the puzzle truth; make ladder and stairs paths "scrubbable" by the input.**

A ladder or stairs move stays the same `MovePath` (same endpoints, same solver action). The player no longer plays it
at a fixed speed to the end: a signed distance `s` along the path (0 = where Sprout started it, `length` = end) moves
forward or backward under the input. Sprout's logical cell (`player->x/y/z`) changes **only** when `s` reaches
`length` (the planned end, exactly as today). If `s` comes back to 0 the move is cancelled and Sprout is free-walking
again in his start cell, which never changed. So the only two ways off a ladder or stairs are its two ends, which are
exactly the solver's states: the solver, `movement.c` rules, levels and `make test` solvability are unchanged.

- **Input mapping (one rule for ladders and stairs)**: project the camera-relative input on the path's entry
  direction (`path.points[0].facing`, the direction Sprout pushed to start it). Dot ≥ `CLIMB_INPUT_DOT` → forward,
  ≤ `-CLIMB_INPUT_DOT` → backward. When the input is perpendicular to that axis (camera looking at the ladder from the
  side), the screen-vertical key decides: screen-up goes up, screen-down goes down. So the key that started the climb
  always keeps climbing, its opposite always goes back, and "up" on screen means up whenever it is not ambiguous.
- **Ladder mounts and dismounts stay canned**: on a ladder path the non-climbing segments (the hop over the top at the
  end of a ladder-up, the step out over the edge at the start of a ladder-down) are "auto" segments: once entered they
  play to their far end at full speed in the direction of travel, ignoring the input. This prevents hanging in the
  air above the void or mid-hop. Stairs have no auto segment.
- **Speed**: one signed `path_speed` approaching `input_sign * segment speed` (`CLIMB_SPEED` on climbing segments,
  `WALK_SPEED` otherwise) with the existing `WALK_ACCEL` / `WALK_DECEL`, so stairs start and stop with the same feel as
  free walking. The path starts at full forward speed (no extra delay after the 0.12 s commit, as today).
- **Ladder grip**: draw Sprout `CLIMB_WALL_OFFSET = 0.24` toward the wall while on a climbing segment, reusing the
  existing `lean` offset (already applied along `player->dir` in `draw_body` and eased by `LEAN_SPEED`). Measured with
  a throwaway probe that skins every frame of `sprout.glb`: the front-most vertex of the `Climb` animation is at
  z = 0.20 to 0.25 model units, so 0.14 to 0.18 world units at `PLAYER_SCALE` 0.7; the ladder rungs' front face is at
  0.416 from the cell center (`ladder.glb` bounds z 0.41 to 0.47). Today the gap is 0.24 to 0.28 units, which is what
  Alexy sees. With 0.24 the hands reach 0.416 at their farthest frame: they touch the rungs without passing through.
  Logical and camera positions are not changed, only the drawn body and its blob shadow (like the push lean).

Rejected:
- **A new "on ladder" player state with its own cell stepping (climb one floor per key press).** Closer to a grid
  game, not to Toad, and Alexy asked to regulate the climb continuously. It would also add intermediate states the
  solver does not know.
- **Letting Sprout leave a ladder at an intermediate floor or step sideways off stairs.** Changes the puzzle rules and
  the solver; nobody asked for it.
- **Screen-vertical keys only on ladders (up = up always).** Breaks the entry: with the camera behind the wall, the key
  that commits the climb is screen-down, which would then immediately climb back down. The projection rule above keeps
  the entry key working in every camera view and still gives up/down when the view is side-on.
- **Moving the logical position to the wall for the ladder.** The ladder cell center is the puzzle position; a
  draw-only offset is enough and keeps collision, Burr hits and camera untouched.
- **A new Blender "hang on ladder" pose.** Freezing the `Climb` animation on its current frame when Sprout stops is
  what Toad does and needs no asset. Can be revisited after playtest.

Cost: a few float operations per frame. No rendering change, no FPS impact.

## Codeur tasks

### 1. `src/world/movement.h` / `movement.c`: pure path helpers (testable, no raylib calls beyond types)

```c
#define CLIMB_INPUT_DOT 0.3f  /* input within about 72 degrees of the path axis counts as forward/backward */

typedef enum { PATH_INSIDE, PATH_AT_START, PATH_AT_END } PathSpot;

/* A ladder or stairs move: played under the input instead of to the end (a change of floor or a climbing point). */
bool movement_path_controlled(const MovePath *path, int start_y);

/* Segment i of a controlled ladder path that plays by itself once entered (the hop over the top, the step out). */
bool movement_path_auto(const MovePath *path, int segment);

float movement_path_length(const MovePath *path, Vector3 origin);

/* Moves *s by delta along the path from origin, clamped to [0, length]. Writes the position, the segment index and
 * the progress t (0..1) inside that segment. Crossing a segment boundary carries the rest of delta over. */
PathSpot movement_path_seek(const MovePath *path, Vector3 origin, float *s, float delta,
                            Vector3 *position, int *segment, float *t);

/* +1 forward, -1 backward, 0 none. want: camera-relative input as a world (x, z) unit vector or zero;
 * screen_y: +1 up key, -1 down key, 0 none. Rule in "Decision". */
int movement_path_input(const MovePath *path, int start_y, Vector2 want, int screen_y);
```

Rules:
- `movement_path_controlled`: `!push && !slide && (end_y != start_y || any point is climbing)`. Flat steps, pushes and
  ice slides keep today's code path untouched.
- `movement_path_auto(path, i)`: the path has a climbing point and `points[i]` is not climbing.
- Segment `i` goes from `i == 0 ? origin : points[i-1].position` to `points[i].position`. `origin` is Sprout's
  position when the path began (after the commit alignment, so not always the cell center: keep it that way).
- `movement_path_seek` returns `PATH_AT_START` when `*s <= 0`, `PATH_AT_END` when `*s >= length`, else `PATH_INSIDE`.
  On `PATH_AT_START` the position is exactly `origin`; on `PATH_AT_END` exactly the last point.
- `movement_path_input`: axis = `DIR_DX/DIR_DZ[points[0].facing]`; `dot = want · axis`;
  `dot >= CLIMB_INPUT_DOT` → +1; `dot <= -CLIMB_INPUT_DOT` → -1; otherwise
  `ascends ? screen_y : -screen_y` with `ascends = end_y > start_y`. No input → 0.

### 2. `src/entities/player.c` / `player.h`: play controlled paths under the input

Tunables, at the top of `player.c` with the others (the one place to tune the feel):
```c
#define CLIMB_WALL_OFFSET   0.24f /* drawn shift toward the wall on a ladder: hands on the rungs (measured) */
#define CLIMB_STEP_DISTANCE 1.0f  /* one ladder sound per floor climbed, either way */
```
Remove `CLIMB_SOUND_INTERVAL` (time-based); keep `CLIMB_SPEED`, `WALK_SPEED`, `WALK_ACCEL`, `WALK_DECEL`,
`PATH_END_SPEED`, `LADDER_HOP`, `STEP_DISTANCE`.

`Player` fields: add `Vector3 path_origin; float path_s; float path_speed; bool path_controlled;`.
Replace `climb_sound_timer` with `float climb_distance`. `segment_start`, `segment_progress` and `path_index` stay for
the non-controlled paths (push frame sync and crate lerp use them).

`begin_path`: set `path_origin = position`, `path_s = 0`,
`path_controlled = movement_path_controlled(&path, player->y)`, `path_speed` = speed of segment 0 (full forward
speed), `climb_distance = CLIMB_STEP_DISTANCE` (so the first rung sounds at once, like today).

`player_update` must pass the input to the path step: store `input_y` (screen-vertical key, -1/0/1) in the Player
next to `input_dir` (`input_dir` is already the world `want`).

New `advance_controlled(Player *player, float dt)`, called instead of `advance_move` when `path_controlled`:
1. Current segment `seg` (from the last seek). If `movement_path_auto(seg)`: `sign` = sign of `path_speed` (forward if
   0), `path_speed = sign * segment speed` at once. Else `sign = movement_path_input(...)`, then approach
   `sign * segment speed` with `WALK_ACCEL` when speeding up and `WALK_DECEL` when slowing or reversing.
2. `movement_path_seek(&path, path_origin, &path_s, path_speed * dt, &position, &seg, &t)`.
3. Facing: on a climbing segment `dir = points[seg].facing` (the wall, whatever the travel). On a walking segment
   `dir = points[seg].facing` when `path_speed > 0`, `opposite(...)` when `path_speed < 0`, unchanged when 0 (Sprout
   turns around on the stairs to walk down them, through the existing `turn_toward`).
4. Animation: climbing segment → `ANIM_CLIMB` with the frame driven by the motion: `frame += (path_speed / CLIMB_SPEED)
   * dt * ANIM_FPS`, wrapped into `[0, keyframeCount)` both ways (plays backward when going down, frozen when hanging
   still). Walking segment → `ANIM_WALK` with `anim_rate = |path_speed| / WALK_SPEED` when
   `|path_speed| >= WALK_ANIM_MIN`, else `ANIM_IDLE`. In `update_animation`, add "climb frame driven by move" to
   `frame_driven_by_move`, and use `anim_rate` for `ANIM_WALK` also while moving (set `anim_rate = 1` in `advance_move`
   as today so the other paths are unchanged).
5. Sound and dust: climbing segment → `climb_distance += |delta|`, play `SFX_CLIMB` each time it reaches
   `CLIMB_STEP_DISTANCE` (subtract it). Walking segment → existing `footstep()` with the distance moved.
6. Hop: on the auto segment that follows a climbing point, `hop = LADDER_HOP * sinf(PI * t)` (today's look).
7. `PATH_AT_END`: run today's end block (factor it out of `advance_move` and call it from both): `moving = false`,
   logical cell = `path.end_*`, landing squash and dust when the floor changed, walk on at `PATH_END_SPEED` if a key is
   held.
8. `PATH_AT_START` (only reachable while `path_speed < 0`): cancel. `moving = false`, `position = path_origin`, logical
   cell unchanged, no squash, `hop = 0`; if a key is held set `velocity = input_dir * WALK_SPEED * PATH_END_SPEED` so
   holding "back" walks Sprout away from the foot of the stairs or the ladder in one motion. Reset `commit_time`,
   `commit_dir`, `free_turn = false` (as `begin_path` does).

Lean (ladder grip): in `player_update`, when `moving && path_controlled` and the current segment is climbing,
`lean_target = CLIMB_WALL_OFFSET`. `draw_body` already shifts the body and its blob shadow along `player->dir`, which
is the wall direction on climbing segments. Nothing else changes in drawing.

`player_hurt` while `moving`: keep the invulnerability blink, skip `start_bump` and the `ANIM_BUMP_HARD` switch (a bump
pose on a ladder looks broken and the stale `bumping` flag would replay after the path). No knock-back while moving,
as today.

### 3. `src/game/game.c`: toggle blocks wait for a Sprout on stairs or a ladder

While `player.moving && player.path_controlled`, add the cell of every path point (`(int)floorf(p + 0.5f)` per axis)
to the extra occupied cells passed to `switches_apply` in `update_switches` (after the Burr cells; the buffer is
`LEVEL_MAX_ENEMIES * 2`: enlarge it by `PATH_MAX_POINTS`). Reason: a toggle that wants to rise but waits on a Burr in
the end cell could rise while Sprout hangs on the stairs, and he would then finish the move inside a block. With
this, the solver's view (the move is atomic, the end cell is taken at once) still holds. Pressure plates are not
changed: the logical cell (the start) keeps pressing its plate until the move ends, exactly like the solver.

Nothing else in `game.c`: pickups, reward, map entrances, crank all already require `player_is_idle`, and the camera
follows `player.position`.

### 4. Edge cases (rules)

- Only ladder and stairs paths are controlled. Flat steps, crate pushes and ice slides are unchanged.
- A path started from an ice cell (`update_ice`) is controlled too; cancelling returns Sprout to the ice cell, and the
  next held key plays a normal ice move.
- Releasing every key on a ladder: Sprout hangs, `Climb` frozen, no sound, no idle fidget (he is not idle).
- Releasing on stairs: Sprout stands on the ramp (Idle), facing his last direction of travel.
- Stopping exactly at the top of the climbing segment of a ladder-up (key released at the last rung): he hangs at the
  top; the hop only starts when he moves forward again.
- Reversing inside an auto segment is impossible by design; the auto segment finishes first.
- Camera rotation while on a ladder or stairs: the mapping follows the new view at once (same as free walking).
- Restart, life lost, menu exit, level change: `player_place` already clears `moving`; also clear `path_controlled`
  and `path_speed` there.
- Burr: hits use `player.position` (unchanged). Hanging more than half a floor up a ladder is out of a Burr's reach:
  accepted, it is a fair Toad-like escape.
- Lotus and petals are only collected when idle in a cell: nothing is picked mid-ladder or mid-stairs (no level puts
  one there; the solver only counts standable cells).
- `assert` in debug: after `PATH_AT_START`, `(x, y, z)` equal the values before `begin_path`; after `PATH_AT_END`, they
  equal `path.end_*`.

### 5. Tests (`tests/test_movement.c`, already linked with `movement.c`)

- `test_path_input`: a hand-built ladder-up path facing north (start y 1, end y 3) and a stairs-down path facing east:
  north input → +1 / -1 as expected; south → the opposite; east with `screen_y = +1` → +1 on the ladder-up,
  -1 on the stairs-down; east with `screen_y = 0` → 0; zero input → 0; diagonal toward the axis (0.707) → forward.
- `test_path_controlled`: on `tests/levels/mechanics_1.txt` and `_2.txt` (ladders and stairs), every ladder and stairs
  plan is controlled; flat steps, pushes and slides are not; `movement_path_auto` is true only for the hop and the
  step out.
- `test_path_seek_ends` on every level (`for_each_level`): for every standable cell and direction whose plan is
  controlled, from `origin` = the cell center: seek by `+length + 1` → `PATH_AT_END` and the position equals
  `(end_x, end_y, end_z)`; then by `-(length + 1)` → `PATH_AT_START` and the position equals origin. Then a fuzz of
  200 random signed deltas in `[-0.3, 0.3]`: the result is `PATH_INSIDE` exactly when `0 < s < length`, every position
  stays within the bounding box of origin and the points, and consecutive positions are never farther apart than
  `|delta| + 1e-4` (no teleport at segment boundaries).
- Existing tests (solver, every level solvable, walk graph) must stay green without change.

### 6. Check with `tools/play.py`

On `--level 1 2` (world 1 level 2: stairs north-west of the start, ladders `n` above) and `--level 1 1` (ladders),
using `hold` steps (find the keys for the default camera with one screenshot first):
- hold toward the stairs ~0.5 s, `wait 0.5`, `shot stairs_mid`: Sprout stopped halfway up the stairs.
- hold the opposite key ~0.3 s, `shot stairs_back`: he turned and walked down part of the way.
- hold toward a ladder ~0.6 s, `wait 0.5`, `shot ladder_hang`: hanging still between two floors, hands on the rungs
  (compare with a shot from before the change: the gap between Sprout and the ladder is gone).
- hold back ~0.3 s, `shot ladder_down`; hold forward 3 s, `shot ladder_top`: he reached the top and stepped on it.
- `burst ladder_climb 8 0.05` while holding, to check the animation plays and the hands stay on the rungs.
- From the top: hold toward the edge above a ladder ~0.6 s, `shot ladder_descend`: he stepped out and climbed down.

## Level-designer tasks

None. No level, asset or animation change is needed. (If Alexy asks after testing for a dedicated "hang" pose, it
would be a new `ClimbIdle` action in `assets/sprout/sprout.blend`; not part of this spec.)

## Order

1. Codeur task 1 (movement helpers) with its tests.
2. Codeur task 2 (player), then task 3 (game.c), then the play.py check.
All in one codeur run; nothing runs in parallel.

## Done when

- `make` builds with no warning; `make test` green, including the three new tests.
- In the game (play.py shots above): Sprout stops on stairs and ladders when the key is released, reverses on the
  opposite key, leaves only at the two ends; the hands touch the rungs while climbing; climb sound plays once per
  floor in either direction and not while hanging.
- Fullscreen FPS on the target machine unchanged (the change is CPU-trivial).
- `contexte.md` sections "Escaliers" and "Échelles" and the vault notes `02 Mécaniques/Échelles.md`,
  `02 Mécaniques/Escaliers.md`, `02 Mécaniques/Grille et déplacement.md` say: climbing and stairs follow the held key,
  release stops, reverse goes back, the move only counts at its ends (main conversation updates them).

## Decisions taken

- **Input = projection on the entry direction, screen up/down only when side-on.** The entry key always keeps going;
  with the camera behind the wall, screen-up climbs down. Revisit if Alexy finds it confusing: lock "up = up" only
  when the camera is side-on or in front.
- **Ladder top and edge are canned (auto) moves.** No hanging mid-hop or over the void.
- **Stairs and ladder use the free-walk acceleration constants**, path starts at full speed after the commit.
- **Release = stop immediately (within `WALK_DECEL`)**, no "finish the move on release" assist. Toad behaves this way.
- **Climb animation frozen when hanging**, played backward when going down; no new asset.
- **`CLIMB_WALL_OFFSET = 0.24`** from measured bounds; tune in `player.c` if a hand clips a rung on screen.
- **Holding "back" at the foot of the stairs or the ladder walks Sprout away in one motion** (no stop at the foot).
- **A plate under the start cell stays pressed until the move ends**, matching the solver's atomic moves.
- **Hanging high on a ladder dodges a Burr**: accepted.

## Blockers

None.
