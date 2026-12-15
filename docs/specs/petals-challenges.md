# Point 5: golden petals and bonus challenges

## Goal

Alexy approved: rewards between the seed and the lotus: (a) small coin-like pickups laid in rows to guide the eye,
counted in the HUD and the save; (b) a bonus challenge per level shown after victory (Toad style), a few simple types,
saved.

Reference: Captain Toad's coin rows (`Captain-Toad-…-Switch.jpg`: a row of coins along a ledge leads the eye), and its
per-level bonus objective revealed after the first clear.

## Decision

### Golden petals (`$`)

- A small golden petal floating 0.35 above the floor, spinning (one turn per 2 s) and bobbing. Same gold in every world
  (coins are universal; the lotus carries the world color).
- Picked up when Sprout passes through the cell (also mid-slide, like lotus). Pop: scale up 1.3 then to 0 in 0.25 s,
  spin fast.
- **Ascending chime**: consecutive pickups within 0.6 s raise the pitch by a semitone each (max +12), reset after. One
  sound file, `SetSoundPitch`. This is the juice that makes a row feel good.
- Petals **respawn on every run** (they are not persistent like lotus). The save keeps the **best count per level**;
  the total shown on the map is the sum of the bests, so replaying never farms.
- Up to `LEVEL_MAX_PETALS 64` per level, typically 10-25.
- Portrait plays happy on a pickup only when it is not already playing an expression (no spam).

### Bonus challenge, one per level

Types (all are counters checked at victory):

| Key in `challenges.txt` | FR | EN |
|---|---|---|
| `petals` | Ramasse tous les pétales | Collect every petal |
| `nohit` | Termine sans perdre de vie | Clear without losing a life |
| `pushes N` | Termine en poussant %d caisses au plus | Clear with %d crate pushes or fewer |
| `cranks N` | Termine en tournant la manivelle %d fois au plus | Clear with %d crank turns or fewer |
| `time S` | Termine en moins de %d s | Clear in under %d s |

("pétale" is masculine in French.)

- File `levels/<world>/challenges.txt`, one line per level: `LEVEL TYPE [N]`, `#` comments. Missing line = no challenge.
- Checked on **every** clear, including the first; a success is saved for good.
- **Shown after the first clear** (Toad): on later visits the title card shows a third line "Défi : …", the pause summary
  shows it with its status, the map pad of that level shows a small medal once done.
- At victory, after the stamp: a plate under "Bravo !" with the medal icon, the challenge text and "Défi réussi !" (medal
  pops, `SFX_CHALLENGE`) or "Pas cette fois" (empty medal). On the very first clear with a failed challenge it reads
  "Nouveau défi : …" so the player learns it exists.
- Timer: level time from the end of the intro hold (point 1) to the victory, paused while paused.

### Save

`progress.dat` version 4: add `bool challenge[WORLD_MAX][LEVEL_MAX_ENTRANCES]`,
`unsigned char petal_best[WORLD_MAX][LEVEL_MAX_ENTRANCES]`, `int petals`. Migration from version 3 by copying the v3
layout and zeroing the new fields (same pattern as the existing migrations).

Rejected: petals as a shop currency (not asked; plan item 3 already uses lotus for customization), persistent petals
(would empty the rows on replay and kill the guiding role), a "find hidden object" challenge type (needs new content per
level; can come later).

Cost: up to 64 small draws (~150 vertices each), under 0.3 ms.

## Codeur tasks

1. `src/world/level.h/.c`: `$` → `BLOCK_EMPTY` + `petals[]`, `petal_count`.
2. `src/render/petal.c/.h` (new): load `assets/collectibles/golden_petal.glb` (fallback: small gold cylinder), draw with
   `lighting_set_rim_boost(0.25)`; pop animation.
3. `src/game/game.c`: `uint64_t petals_taken`, run counters `hits`, `pushes`, `cranks`, `level_time`; pickup in
   `collect_under_player` (shared loop with lotus); push count where the push path starts (`player.c`, the
   `SFX_PUSH_START` spot: expose `bool player_push_started(Player*)` consumed once); crank count on successful
   `crank_start`; hits from point 4. At victory: update `petal_best`, `petals`, evaluate the challenge, save.
4. `src/game/world.c/.h`: `challenges_load(const WorldInfo*, Challenge out[LEVEL_MAX_ENTRANCES])` with
   `typedef struct { ChallengeType type; int value; } Challenge;` (`CHALLENGE_NONE` default). Load with the world.
5. `src/core/progress.c/.h`: version 4, migration, `progress_set_petals(p, w, l, count)`,
   `progress_complete_challenge(p, w, l)`.
6. `src/core/sfx.c/.h`: `SFX_PETAL` `assets/music/world/petal.wav` and `void sfx_play_pitch(Sfx, float pitch)`;
   `SFX_CHALLENGE` `assets/music/ui/challenge.mp3`.
7. UI (`src/ui/ui.c`, `game_draw.c`, `game_menu.c`):
   - level HUD: petal icon `assets/hud/petal_icon.png` + "×N" (run count) on a row between the portrait and the lotus
     slots, same number style, small pop on pickup;
   - map counters: seeds, lotus, petals (third row);
   - title card third line (challenge, only if the level was completed before);
   - pause summary: "Pétales %d / %d" and the challenge with medal state;
   - victory plate (above);
   - map labels: medal dot on pads whose challenge is done (`assets/hud/challenge_medal.png`, 40 % of the label size,
     top-right corner).
8. `src/core/i18n.c/.h`: `TXT_CHALLENGE_PETALS`, `TXT_CHALLENGE_NOHIT`, `TXT_CHALLENGE_PUSHES`, `TXT_CHALLENGE_CRANKS`,
   `TXT_CHALLENGE_TIME` (table above), `TXT_CHALLENGE_LABEL` { "Défi : %s", "Challenge: %s" }, `TXT_CHALLENGE_DONE`
   { "Défi réussi !", "Challenge cleared!" }, `TXT_CHALLENGE_FAILED` { "Pas cette fois", "Not this time" },
   `TXT_CHALLENGE_NEW` { "Nouveau défi : %s", "New challenge: %s" }, `TXT_PAUSE_PETALS` { "Pétales %d / %d",
   "Petals %d / %d" }.
9. `src/game/editor.c`: tile "Petal" `$`.
10. `src/world/solver.c`: petals count as reachable targets like lotus; CLI JSON adds `"petals": {"total": N,
    "reachable": M, "unreachable": [[x,y,z], ...]}` and `"challenge": {...}` read from `challenges.txt` when the CLI is
    given a world level.
11. Tests: every petal reachable on every level (solver); `challenges.txt` of each world parses, has a line per level,
    `petals` only where `petal_count > 0`, `nohit` only where `enemy_count > 0`, `pushes` only with crates, `cranks` only
    with a crank; progress v3 → v4 migration keeps completed levels and lotus; `petal_best` never decreases.

## Level-designer tasks

Assets (task A):
- `assets/collectibles/golden_petal.glb`: one curved teardrop petal 0.28 tall, gold #F2C14E with a lighter edge
  #FFE08A, origin at its center bottom, under 200 vertices.
- `assets/hud/petal_icon.png` (256×256, same outline style as `crystal_lotus_icon.png`),
  `assets/hud/challenge_medal.png` and `challenge_medal_empty.png` (256×256, a round gold medal with a leaf, silhouette
  version for empty).
- Sounds: `assets/music/world/petal.wav` (bright short pling, 0.2 s, original, not a coin sound from any game),
  `assets/music/ui/challenge.mp3` (1.5 s cheerful jingle).

Levels (task E, after codeur tasks 1-10):
- Petal rows in every level of worlds 1 and 2 and the new 1-5, 1-6: 10-25 per level, in rows of 3-6 that **lead the
  eye** (toward a ladder, along a ledge to a lotus, across a crate bridge, around a corner that hides something). Some
  on optional paths. Never on the seed, a lotus or the start.
- `levels/world_1/challenges.txt` and `levels/world_2/challenges.txt`: one challenge per level, mixing types; values
  tight but fair (the designer's own best + a little margin). World 1 level 6: `nohit`.
- `make test` after each level; update the level notes in the vault (petals, challenge).

## Done when

- Internal run: picking up a row shows the counter rising and the pitch climbing; victory shows the challenge plate;
  replay shows the challenge in the title card; map shows the medal and the petal total.
- Old `progress.dat` (v3) loads with its progress intact.
- `make test` green, budget of `toad-pass-2.md`.

## Decisions taken

- Petals respawn each run; the save keeps the best per level.
- 5 challenge types, checked on every clear, revealed after the first.
- Characters `$`; file `challenges.txt` per world.

## Blockers

None.
