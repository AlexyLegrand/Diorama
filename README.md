# Diorama

A 3D voxel puzzle game written in C99 with [raylib](https://www.raylib.com/).
Guide Sprout through small floating dioramas: push crates, climb stairs and ladders,
turn cranks to move platforms, slide on ice, and reach the golden seed.
Two worlds so far: **Prairie** (4 levels) and **Banquise** (8 levels, ice and snow).

## Build and run

### Linux

Requirements: `gcc`, `make` and raylib installed in `/usr/local` (X11).

### Windows

Requirements: [MSYS2](https://www.msys2.org/). In the **MSYS2 UCRT64** terminal, install the toolchain once:

```sh
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib make
```

Then build from the MSYS2 UCRT64 terminal (the binary is `diorama.exe` and needs the
MSYS2 DLLs, so launch it from there rather than by double-clicking).

### Commands

```sh
make        # build ./diorama (diorama.exe on Windows)
make run    # build and launch
make test   # movement and ice tests, level solver (C and CLI), challenges, i18n check
make clean  # remove obj/ (fclean also removes the binary)
```

Run the game from the project root (it loads `levels/` and `assets/` with relative paths).

## Controls

| Action | Default key | Mouse |
|---|---|---|
| Move (free walking, two keys for diagonals; walk into a crate, ladder, stairs or crank to use it) | W A S D (Z Q S D on AZERTY) | |
| Climb a ladder or take stairs (hold to keep going, release to stop, opposite key to go back) | W A S D | |
| Switch between close and wide camera view | C | |
| Restart level | R | |
| Rotate / tilt camera | Arrow keys | |
| Zoom | | Wheel |
| Navigate menus | Arrow keys | Hover |
| Confirm / enter a level | Enter or Space | Left click (menus) |
| Pause / back | Escape | Right click (settings) |
| Level editor (in a level or on the map) | F2 | |

Settings (saved to `settings.dat`; game progress goes to `progress.dat`): language (French or English), music volume, sound effects volume, fullscreen, FPS counter, mouse on/off in menus, camera shake,
and rebindable movement and restart keys.

## Music

| File | When |
|---|---|
| `assets/music/world/diorama_ambiance.wav` | Title and settings screens |
| `assets/music/world/diorama_ambiance_version_longue.wav` | World map and levels (keeps playing between them) |

## Structure

```
src/
  core/       orbit camera, settings, progress save, sound effects, i18n, per-world asset paths, test script runner
  world/      level loading, movement, platforms, block types, pressure plates, Burr patrol, solver
  render/     blocks, lighting, shadows, post-processing, vegetation, sky, backdrop, snow, 3D title logo, rocket
  entities/   player, crank, Burr enemy
  game/       game states, worlds, menus (title, pause, victory), update and rendering
  ui/         menus, HUD, settings screen, font and text drawing
levels/       worlds.txt, title scene, one folder per world (map + levels, .txt and .sky)
assets/       .glb models and Blender sources, music and sound effects (assets/music/),
              logo, rocket, font (assets/fonts/), per-world overrides (assets/worlds/)
tests/        unit tests and test levels
tools/        game driving, Blender export and model inspection (see tools/README.md), level solver (tools/level_solver/)
docs/         references (notes from other games), feature specs (docs/specs/), level rules and validation workflow
reports/      solver results and puzzle / QA reviews, one folder per level
```

## Level editor

Press **F2** in a level or on a world map to edit it in place:

| Action | Key |
|---|---|
| Move the cursor | Walk keys (relative to the camera), PageUp / PageDown for the floor |
| Pick a tile | Tab / Shift+Tab |
| Place / erase | Space / Backspace |
| Rotate stairs and ladders, change an entrance number | R |
| Resize width / depth / height | F5 F6 / F7 F8 / F9 F10 |
| Save to the level file | Ctrl+S |
| Play the edited level | F2 or Escape |

`make test` runs a solver on every level: the golden seed, every lotus and every map entrance must be reachable.
To open a level directly: `./diorama --level WORLD LEVEL` (for example `./diorama --level 1 2`).
To open a world map directly: `./diorama --map WORLD`.
To log the FPS once per second (one integer per line): `./diorama --fps-log FILE`.
To solve a level and list its dead ends: `python3 tools/level_solver/solve.py levels/world_1/level_3.txt` (see `tools/level_solver/README.md`).
To run the game in a hidden window from a script (used by `tools/play.py`): `./diorama --hidden --size WxH --script FILE --out DIR [--level W L | --map W | --file PATH]`.

## Languages

The game is in French and English (switch in **Settings**). Every on-screen text lives in
`src/core/i18n.c`, one line per text with both languages; `make test` checks that each text exists in both
languages with the same `%d` / `%s` placeholders.

## Font

All text uses **Lilita One** (`assets/fonts/LilitaOne-Regular.ttf`), loaded with the French accented
characters. It is licensed under the SIL Open Font License (`assets/fonts/OFL.txt`), which must ship
with the game. If the file is missing, the game falls back to raylib's default font.

## Level format

A level `levels/<name>.txt` stacks horizontal layers separated by a blank line,
from bottom to top. Each layer is a grid of characters (max 12 wide × 10 high × 12 deep).

| Char | Block | Char | Vegetation |
|---|---|---|---|
| `.` | empty | `T` | round tree |
| `@` | player start | `P` | pine tree |
| `#` | ground | `B` | bush |
| `i` | ice (Sprout slides until blocked) | | |
| `c` | crate | `F` | fern |
| `*` | golden seed (goal) | `g` | grass |
| `k` | crank | `f` | flowers |
| `p` | platform | `m` | mushrooms |
| `^ > v <` | stairs (N E S W) | `I` | ivy (on ground) |
| `n e s w` | ladder (N E S W) | `V` | vine (on ground) |
| `1`–`9` | level entrance (world map) | | |
| `+` | portal to the next world (world map) | | |
| `-` | portal to the previous world (world map) | | |
| `o` | crystal lotus (up to 32 per level) | `=` | fence (does not block) |
| `$` | golden petal | `!` | sign |
| `S` `W` `K` | ground in stone, wood, brick | `H` | pillar (snowman in world 2) |
| `_` | pressure plate (pressed by Sprout or a crate) | | |
| `R` | toggle block, raised at start (lowers while a plate is pressed) | | |
| `L` | toggle block, lowered at start (rises while a plate is pressed) | | |
| `X` `Z` | Burr enemy patrolling along the X / Z axis | | |

The `.sky` file with the same name places the decor: one object per line,
`kind x y z scale yaw` (position relative to the level center), `#` for comments.
The `sun` element only sets the sun's distance and size: it is always placed in the real light direction.

Optional settings lines in the same file:

| Line | Effect |
|---|---|
| `fog r g b` | fog / horizon color (0–1) |
| `sun r g b` | sunlight color |
| `sky r g b r g b r g b` | sky gradient (top, middle, horizon) |
| `strata r g b r g b r g b` | colors of the cliff layers under the island |
| `snowfall N` | falling snow, N flakes |

## Worlds

Worlds are listed in play order in `levels/worlds.txt`, one per line: `<folder> <French name>|<English name>`.
A world unlocks once every level of the previous world is completed; walk onto the `+` portal of
the world map to travel to it, and onto `-` to go back.

Each world folder `levels/<folder>/` holds:
- `map.txt` (+ `map.sky`): the world map, with one entrance `1`–`9` per level, a `-` portal
  (except the first world) and a `+` portal (except the last world);
- `level_1.txt` … `level_N.txt` (+ `.sky`): one level per map entrance;
- `challenges.txt`: one bonus challenge per level, `LEVEL petals | nohit | pushes N | cranks N | time S`.

To add a level, create `level_N.txt` in the world folder and place entrance `N` on its `map.txt`.
To add a world, create its folder and add a line to `levels/worlds.txt`.
A world can override any model or sound by putting a file with the same name in `assets/worlds/<folder>/`
(for example `assets/worlds/world_2/block.glb` for snowy blocks); missing files fall back to the default ones.
`make test` checks that every world has its map, portals and level files.
