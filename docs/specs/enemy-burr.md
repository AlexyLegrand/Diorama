# Point 4: first enemy, the Burr (« Bogue »)

## Goal

Alexy approved: a simple enemy patrolling on the grid (back and forth), costs a life on contact (`game_lose_life()`
exists), also usable as a puzzle obstacle (for example blocked by a crate). Introduce it in at least one level, keep the
solver valid and decide how the solver treats it.

Reference: Captain Toad's slow patrolling enemies: readable, telegraphed, avoidable without reflexes; a hit costs health,
gives a short invulnerability, never an instant fail. Public "détente" (Q3 ✅).

## Decision

**The Burr** (FR « Bogue », EN "Burr"): a round chestnut-burr bug with soft spikes, two little feet and grumpy eyebrows.
Original design.

Rules:
- Characters: `X` patrols along the X axis (starts east), `Z` along the Z axis (starts south). The cell is empty, on a
  walkable block. Up to `LEVEL_MAX_ENEMIES 8`.
- Moves cell to cell at `BURR_SPEED 1.4` cells/s (Sprout walks faster, so he can always outpace or cross it).
- At each cell center it checks the next cell: it may enter only an empty cell (not seed, ladder, stairs, prop, crate,
  toggle block, plate is fine) whose floor is walkable (ground, ice, crate, platform, raised toggle) and that no other
  Burr occupies or targets. Otherwise it **turns around**: 0.35 s pause with a little hop and a puff (the telegraph),
  then walks back. Both sides blocked: it idles in place.
- The lane is never stored: it follows the live level, so a pushed crate, a rotated platform or a toggle block shortens
  it. That is the puzzle use: a crate pushed into its corridor confines it.
- **Crates vs Burr**: a crate cannot be pushed or slid into a cell a Burr occupies or targets (Sprout bumps, as against a
  wall). A crate that **falls** into a Burr's cell knocks it out (poof, petals of dust, `SFX_BURR_POOF`), a small
  surprise reward; the Burr is gone until restart.
- **Contact**: same floor (`|dy| < 0.5`) and horizontal distance < `BURR_HIT_RADIUS 0.6` → `game_lose_life()`. Then:
  hit-stop 0.08 s, `camera_shake()`, `SFX_HURT`, portrait hurt (point 7), Sprout plays `ANIM_BUMP_HARD` (unused today)
  and gets a knock-back velocity of 4 units/s away from the Burr along the nearest axis (free-walk collision clamps it,
  input locked 0.35 s through the existing `bump_lock`), invulnerable 1.5 s (blink at 10 Hz). The Burr turns around and
  pauses 0.6 s. During a scripted path (ladder, stairs, push) no knock-back, only the hit and invulnerability.
  At 0 lives the existing restart happens.
- Platforms: the crank refuses to turn (bump) while a Burr stands on a platform cell or on a target cell, like Sprout.
- Toggle blocks treat Burr cells as occupied (point 6).

**Solver: Burrs are ignored.** They never remove a path for good: Sprout is faster, a lane is one cell wide, and the worst
case costs one life out of three. A puzzle where the Burr must be confined by a crate is still solvable in the solver's
sense (Sprout could tank a hit), so the **no-hit intended route is the level-designer's responsibility**, checked by the
`nohit` bonus challenge (point 5) and by the internal runner. Rejected: modelling lanes in the BFS (lanes depend on timing
and on which side of a crate the Burr is when it is pushed: not decidable without time in the state, and the state space
would explode).

Visual: static mesh with **procedural animation** (bob, waddle tilt ±8°, squash on turn, spin 180° in 0.2 s), no
skeleton: cheapest and enough. Up to 8 draws of a ~1 500-vertex model.

## Codeur tasks

1. `src/world/level.h/.c`: `enemy_count`, `GridPos enemies[]`, `Direction enemy_dirs[]` (X → east, Z → south); parsed
   cells are `BLOCK_EMPTY`.
2. `src/world/patrol.c/.h` (new, pure): `bool patrol_can_enter(const Level*, int x, int y, int z)`.
3. `src/entities/burr.c/.h` (new): `Burr` state (cell, target cell, position, dir, pause, alive, anim phase);
   `burrs_reset(const Level*)`, `burrs_update(Level*, float dt)`, `burrs_draw(void)`,
   `int burrs_cells(GridPos *out, int max)` (occupied + target cells), `bool burrs_hit(Vector3 player_pos)`,
   `burrs_turn_from(Vector3 player_pos)`, `burrs_crush_at(GridPos)`. Tunables at the top of the file.
4. `src/world/movement.h/.c`: `Level` gets `bool crate_blocked[H][W][D]` (zero in the solver). Crate push targets and
   crate slide continuation refuse blocked cells. The game fills it from `burrs_cells` before `player_update` and clears
   it after. Falls ignore it; `game.c` checks after a crate lands whether it is in a Burr cell → `burrs_crush_at`.
5. `src/entities/player.c/.h`: `player_hurt(Player*, Vector2 away)` (knock-back, `ANIM_BUMP_HARD`, invulnerability
   timer), `bool player_invulnerable(const Player*)`; `player_draw` blinks while invulnerable.
6. `src/game/game.c`: update Burrs in `update_world` (not in `STATE_WON`, not during hit-stop), contact test, crank
   refusal, hit flow above; count hits for the `nohit` challenge (point 5). `game_draw.c` draws Burrs in `draw_world`
   (also in the shadow pass) plus a soft shadow disc like vegetation.
7. `src/core/sfx.c/.h`: `SFX_HURT` `assets/music/player/hurt.mp3`, `SFX_BURR_TURN` `assets/music/world/burr_turn.mp3`
   (very quiet huff), `SFX_BURR_POOF` `assets/music/world/burr_poof.mp3`. Optional files.
8. `src/game/editor.c`: tiles "Burr" `X` / `Z` (R key cycles `XZ`).
9. `src/world/solver.c`: no rule change; CLI JSON adds `"enemies": N` and a `"warnings"` entry "enemies ignored by the
   solver" when N > 0.
10. Tests (`tests/levels/burr.txt` + unit tests driving `burrs_update` with a fixed dt, no rendering):
    turns at a void edge, at a wall, at a crate; two Burrs facing each other turn without overlapping; a crate push into a
    Burr cell is refused; a crate falling into a Burr cell crushes it; `burrs_hit` true at 0.5, false at 0.7 or on another
    floor.

## Level-designer tasks

Assets (task A):
- `assets/enemy/burr.glb` (+ `assets/enemy/burr.blend`): body sphere 0.55 wide, 24 soft cone spikes with rounded tips,
  olive-brown body #8A6A3A, spike tips cream #E8D9A8, feet #4A3020, white eyes with black pupils, thick dark eyebrows;
  origin bottom center, facing the same axis as `sprout.glb`; under 1 500 vertices; no armature.
- Sounds (ElevenLabs, credits): `assets/music/player/hurt.mp3` (short cute "oof" squeak, no words, 0.4 s),
  `assets/music/world/burr_turn.mp3` (tiny grumpy huff, 0.3 s, quiet), `assets/music/world/burr_poof.mp3` (soft pop +
  sparkle, 0.5 s).

Level (task D): **World 1, level 6 "Patrouille"** after codeur tasks 1-6:
- 1) a Burr patrols an open plaza Sprout must cross (safe crossing, learn the timing); 2) a 1-wide corridor to the seed
  patrolled end to end; 3) a crate beside the corridor: pushing it into the corridor confines the Burr to a dead end;
  4) twist: a lotus behind a second Burr whose lane is cut by dropping a crate from the floor above.
- The intended route needs no hit; write it in the vault note. 3 lotus, materials, props, petals.
- Entrance `6` on `levels/world_1/map.txt` reachable by the map solver, `level_6.sky`.
- Vault note `Niveaux/Monde 1 - Niveau 6.md`.

## Done when

- Unit tests above green, `make test` green.
- Internal run on world 1 level 6: burst while walking into the Burr shows the hurt flow (portrait hurt, blink, lives
  ×2); a scripted no-hit route reaches the seed.
- Budget of `toad-pass-2.md`.

## Decisions taken

- Name Burr / Bogue, characters `X`/`Z`, speed 1.4 cells/s, hit radius 0.6, invulnerability 1.5 s.
- Solver ignores Burrs; designers guarantee a no-hit route.
- Falling crates knock Burrs out; pushed crates cannot enter their cells.
- Procedural animation, no skeleton.

## Blockers

None.
