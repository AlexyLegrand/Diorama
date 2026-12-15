# Audio

The game uses two music tracks and the sound effects below; a missing file is simply silent.
Not used yet: `player/push.mp3`, `world/seed_idle.mp3` and `world/bird.mp3`.
`world/crate_slide.mp3` and `world/platform_move.mp3` loop while the crate or platform moves.

## Music (looping, in world/)

| File | When |
|---|---|
| `world/diorama_ambiance.wav` | Title and settings screens |
| `world/diorama_ambiance_version_longue.wav` | Everywhere after the title menu (world map and levels) |

## player/ — Sprout animations

| File | Animation |
|---|---|
| `step_1.mp3` … `step_4.mp3` | `Walk` (footsteps, picked at random) |
| `climb.mp3` | `Climb` (ladder) |
| `push_start.mp3` | `PushStart` |
| `push.mp3` | `Push` |
| `crank.mp3` | `Crank` (effort) |
| `victory.mp3` | `Victory` (cheer) |
| `hurt.mp3` | Hit by a Burr (life lost) |
| `bump.mp3` | Move blocked (wall, stuck crate) |

## world/ — objects and ambience

| File | Source |
|---|---|
| `crate_slide.mp3` | Crate sliding |
| `crate_land.mp3` | Crate stops |
| `crank_turn.mp3` | Crank gear (`Turn`) |
| `platform_move.mp3` | Platform moving |
| `platform_stop.mp3` | Platform arrives |
| `seed_idle.mp3` | Golden seed shimmer (loop) |
| `seed_collect.mp3` | Golden seed collected (`Collect`) |
| `ambience_wind.mp3` | Wind and foliage (loop) |
| `bird.mp3` | Bird flaps / chirps |
| `burr_turn.mp3` | Burr turns around (very quiet huff) |
| `burr_poof.mp3` | Burr knocked out by a falling crate |
| `plate_down.mp3` / `plate_up.mp3` | Pressure plate pressed / released |
| `block_move.mp3` | Toggle block rises or lowers |
| `petal.wav` | Golden petal picked up (pitch rises along a row) |

## ui/ — menus and transitions

| File | Event |
|---|---|
| `move.mp3` | Menu selection changes |
| `confirm.mp3` | Confirm |
| `back.mp3` | Back (Escape) |
| `volume.mp3` | Volume changed |
| `key_bound.mp3` | Key rebound |
| `entrance.mp3` | Standing on a level entrance |
| `locked.mp3` | Locked level |
| `transition.mp3` | Entering / leaving a level |
| `restart.mp3` | Level restarted |
| `unlock.mp3` | New level unlocked |
| `challenge.mp3` | Bonus challenge cleared |
