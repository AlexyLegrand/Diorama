# AGENTS.md: guide to the Diorama repository

Read this first when you need to find something in this repo. It tells you what each folder holds,
where to look for a given task, and how to check your work.

Diorama is a relaxing 3D voxel puzzle game in **C99 + raylib**, inspired by *Captain Toad: Treasure Tracker*.
Sprout walks cell by cell on small floating dioramas (stairs, ladders, crates, cranks rotating platforms)
to reach the golden seed. 2 worlds, 7 levels, French and English.

---

## 1. Where to look first

| You need to… | Read |
|---|---|
| Understand the game, its mechanics, what is done and the plan | `contexte.md` (French) |
| Know a design decision before changing behaviour | `question_answer.md` (French). Never contradict a ✅ decision |
| Build, run, controls, level format, editor, worlds | `README.md` |
| Drive the game, take screenshots, export Blender models | `tools/README.md` |
| Add a third-party asset | `assets/CREDITS.md` (CC0 preferred, list it before committing) |
| Know which sound plays when | `assets/music/README.md` |
| Visual references (Captain Toad) | `docs/references/README.md` |
| Alexy's ideas, future mechanics, art direction notes | Obsidian vault `~/Downloads/Obsidian/Notes/Projets/Diorama/` (start at `00-Index.md`) |

`contexte.md` is the most complete document. When it and the code disagree, the code wins. Point out the mismatch.

---

## 2. Repository map

```
Diorama/
├── AGENTS.md              this guide
├── CLAUDE.md              Claude Code rules (commands, rules, subagents, Obsidian sync)
├── README.md              build, controls, level format, editor, worlds (English)
├── contexte.md            game concept, mechanics, status, plan (French)
├── question_answer.md     design Q&A with status ✅ 🕓 ❓ (French)
├── Makefile               all, run, test, clean, fclean, re
├── .claude/agents/        subagents: level-designer.md, codeur.md
│
├── src/                   C99 sources (one module = one .c + .h)
│   ├── main.c             window 1280×720 (resizable, min 800×450), audio, 60 FPS, --level W L, main loop
│   ├── core/              engine-level services
│   │   ├── camera.c/.h        OrbitCamera: 45° yaw steps, 3 pitch steps, zoom, fit to level size
│   │   ├── i18n.c/.h          ALL on-screen text: TextId enum (.h) + FR/EN strings (.c), tr(id)
│   │   ├── progress.c/.h      Progress save (progress.dat): completed levels, seeds, collectibles
│   │   ├── settings.c/.h      settings.dat: key bindings (Action), volumes, fullscreen, FPS, mouse, language
│   │   └── sfx.c/.h           Sfx enum (one-shots) + SfxLoop (crate, platform, seed loops)
│   ├── world/             pure game rules, no rendering (used by the tests)
│   │   ├── blocktype.c/.h     BlockType enum, Direction, Cell, BLOCK_INFO (solid, walkable_on, color)
│   │   ├── level.c/.h         Level struct, .txt parser (level_load / level_parse), limits, level_draw
│   │   ├── movement.c/.h      movement_plan / movement_apply: walking, stairs, ladders, crate push and fall
│   │   └── platform.c/.h      platform_rotate: 90° rotation of all platforms around their pivot
│   ├── entities/
│   │   ├── player.c/.h        Sprout: model, animations (PlayerAnim), path following, push, crank, bump, squash
│   │   └── crank.c/.h         CrankAnim: crank turn and animated platform rotation
│   ├── game/              game flow
│   │   ├── game.h             Game struct and GameState (TITLE, SETTINGS, MAP, PLAYING, WON, PAUSED, CONFIRM_NEW, EDITOR)
│   │   ├── game.c             init, update, state machine, transitions, worlds, rocket, lives, collectibles
│   │   ├── game_draw.c        frame rendering of every state
│   │   ├── game_menu.c        title, pause, victory and confirm menus
│   │   ├── game_internal.h    helpers shared between game*.c files
│   │   ├── world.c/.h         levels/worlds.txt loading, WorldInfo, level paths
│   │   └── editor.c/.h        in-game level editor (F2), saves back to the .txt
│   ├── render/            everything visual
│   │   ├── block_render.c     draws cells with the .glb block models, seed reward animation
│   │   ├── lighting.c         main shader: sun, ambient occlusion from neighbours, fog, shadow sampling
│   │   ├── shadow.c           sun shadow map (2048)
│   │   ├── postfx.c           post-process: tilt-shift, saturation/contrast, grading, bloom, FXAA
│   │   ├── sky.c              3-tone sky background, vignette
│   │   ├── backdrop.c         decor from .sky files (SkyKind: clouds, sea, sun, islands, rainbow, bird)
│   │   ├── vegetation.c       wind-animated vegetation from level characters
│   │   ├── dressing.c         automatic grass tufts and grass fringe on free edges
│   │   ├── collectible.c      crystal lotus (hue per world, ghost if already collected)
│   │   ├── crystal_hue.c      recolors crystal-hue pixels to the world hue
│   │   ├── dust.c             dust particles (steps, landing)
│   │   ├── rocket.c           rocket model, fire and smoke
│   │   └── title_logo.c       3D logo on the title island
│   └── ui/
│       ├── ui.c/.h            font, scaling, menus, HUD (portrait, lives, lotus slots), map HUD, level card
│       └── settings_menu.c    settings screen
│
├── levels/                game content (plain text, see section 4)
│   ├── worlds.txt         world list in play order: `<folder> <FR name>|<EN name>`
│   ├── title.txt/.sky     title screen scene
│   ├── world_1/           Prairie: map.txt/.sky + level_1..4.txt/.sky
│   └── world_2/           Ravins: map.txt/.sky + level_1..3.txt/.sky
│
├── assets/                one folder per asset family: .blend source + exported .glb + preview .png/.gif
│   ├── blocks/            block, crate, stairs, ladder (blocks.blend)
│   ├── sprout/            player model (sprout.glb is current; v1/v2 are older), preview/ frames
│   ├── push/ crank/ rocket/   Sprout variants and props for those actions
│   ├── reward/            golden seed
│   ├── collectibles/      crystal lotus
│   ├── vegetation/        trees, bush, fern, grass, flowers, mushrooms, ivy, vine, grass fringe
│   ├── sky/               clouds, cloud sea, sun, islands, rainbow, bird, sky dome
│   ├── logo/              2D and 3D logo, window icon
│   ├── hud/               HUD icons, Sprout portrait sheets, hud_mockup.png
│   ├── fonts/             Lilita One + OFL.txt (must ship with the game)
│   ├── music/             world/ (music, ambience, objects), player/, ui/ sound effects
│   └── CREDITS.md
│
├── tests/
│   ├── test_movement.c    movement rules, level solver, world structure, i18n check
│   └── levels/            mechanics_1..4 (old world 1), max_size, too_wide/high/deep, unsolvable
│
├── tools/                 see tools/README.md
│   ├── play.py            launch the game, send keys, take screenshots into tools/out/
│   ├── export_glb.sh      headless Blender export .blend → .glb (+ blender_export.py)
│   ├── glb_info.py        inspect a .glb, warns on mixed animations (exit 1)
│   ├── make_grass_fringe.py, make_chime.py   asset generators
│   └── .deps/             numpy for Blender export (git-ignored)
│
├── docs/references/       reference screenshots (images git-ignored, copyrighted) + README
│
└── git-ignored at runtime: diorama (binary), obj/, progress.dat, settings.dat, tools/out/, *.blend1
```

---

## 3. How the code fits together

- **Main loop**: `main.c` → `game_init` → `game_update` + `game_draw` every frame → `game_unload`.
- **Game flow**: `Game` (in `game/game.h`) holds everything: current `GameState`, loaded `Level`, `Player`,
  camera, skies, worlds, `Progress`, menus, transition state. States change through `begin_transition` (fade to black).
- **Rules vs rendering**: `world/` holds the rules and does not depend on rendering, so `tests/test_movement.c`
  compiles it alone. A rule change goes in `world/`. How it looks goes in `render/` or `entities/`.
- **A move**: input → `movement_input_direction` (relative to the snapped camera yaw) → `movement_plan`
  builds a `MovePath` (walk, stairs, ladder or push) → `player_update` animates it → `movement_apply` commits it to the `Level`.
- **Cells**: `Level.cells[y][x][z]` of `Cell { BlockType, Direction }`. Vegetation is stored apart in `Level.decor`,
  collectibles in `Level.collectibles`, map entrances and portals in their own fields.

### Hard limits (change them consciously, tests check some)
| Limit | Value | Where |
|---|---|---|
| Level size | 12 wide × 10 high × 12 deep | `world/level.h` |
| Entrances per map | 9 | `LEVEL_MAX_ENTRANCES` |
| Collectibles per level | 32 | `LEVEL_MAX_COLLECTIBLES` |
| Decor items per level | 256 | `LEVEL_MAX_DECOR` |
| Worlds | 8 | `WORLD_MAX` in `core/progress.h` |
| Sky elements per .sky | 32 | `BACKDROP_MAX_ELEMENTS` |

---

## 4. Data formats

- **Level `.txt`**: horizontal layers from bottom to top, separated by a blank line. The full character table is in
  `README.md` ("Level format"). Main ones: `.` empty, `#` ground, `@` start, `*` seed, `c` crate, `k` crank,
  `p` platform, `^ > v <` stairs, `n e s w` ladders, `o` lotus, `1-9` entrances, `+ -` portals, letters for vegetation.
- **`.sky`**: one decor object per line, `kind x y z scale yaw`, relative to the level center, `#` comments.
- **`worlds.txt`**: `<folder> <French name>|<English name>`, one world per line, in play order.
- A world folder needs `map.txt` (+ `.sky`) with one entrance per level, `-` portal (except first world),
  `+` portal (except last world), and `level_N.txt` (+ `.sky`) for each entrance.

---

## 5. Recipes

**Add a level**: write `levels/world_X/level_N.txt` + `.sky`, place entrance `N` on that world's `map.txt`,
then `make test` (the solver must reach the seed, every lotus and every entrance). You can also edit in game with F2.

**Add a world**: create `levels/world_X/` with its map and levels, add a line to `levels/worlds.txt`, fix the portals.

**Add a mechanic / block**: `BlockType` + `BLOCK_INFO` (`world/blocktype.*`) → parser character (`world/level.c`)
→ rules (`world/movement.c` or a new `world/` module) → drawing (`render/block_render.c`) → editor tile list
(`game/editor.c`) → tests in `tests/test_movement.c` (+ a test level) → README level table → `contexte.md`.

**Add on-screen text**: new `TextId` in `core/i18n.h` (before `TXT_COUNT`) + both FR and EN strings in `core/i18n.c`,
with the same `%d` / `%s`. `make test` fails otherwise. Never hard-code a visible string.

**Add a sound**: file in `assets/music/<player|world|ui>/`, new `Sfx` (or `SfxLoop`) in `core/sfx.h`, load it in
`core/sfx.c`, call `sfx_play`. Update `assets/music/README.md`. A missing file is silent, not an error.

**Add or update a 3D model**: model in Blender (one model per scene), `tools/export_glb.sh FILE.blend OUT.glb [OBJECT...]`,
check with `python3 tools/glb_info.py OUT.glb` (no warning), load it in the matching `render/` module.

**Add a sky decor kind**: new `SkyKind` in `render/backdrop.h`, model in `assets/sky/`, parsing and drawing in `backdrop.c`.

---

## 6. Check your work

```sh
make                                   # must build with zero warnings (-Wall -Wextra -std=c99)
make test                              # movement rules, level solver, worlds, i18n
./diorama --level 1 2                  # open world 1, level 2 directly
uv run tools/play.py --level 1 2 "wait 2" "shot start" "hold z 0.8" "burst walk 8 0.1"
```
Then look at the screenshots in `tools/out/`.

`play.py` gotchas: keys are physical positions (forward is `z` on AZERTY); it sends keys to the focused window,
so nothing else should take focus; screenshots do not work in fullscreen (it uses default settings unless `--keep-settings`).

---

## 7. Rules and gotchas

- Run the game **from the repo root**: assets and levels use relative paths.
- Linux needs raylib in `/usr/local`. Windows builds in the MSYS2 UCRT64 shell only.
- Never commit: `.blend1`, `tools/out/`, `tools/.deps/`, images in `docs/references/`, `progress.dat`, `settings.dat`.
- Third-party assets must be CC0 (or compatible) and listed in `assets/CREDITS.md` first.
- The game is for a relaxed audience: no undo by design (R restarts), no hints, no game over (lives reset the level).
- Keep the soft, rounded low-poly style and the warm late-afternoon light. See the art direction notes in the vault.

## 8. Possibly stale information

- `contexte.md` says the lotus pickup sound `collectible.mp3` is not created yet, but `assets/music/world/collectible.wav`
  exists and `SFX_COLLECTIBLE` is in `core/sfx.h`. Check the code before relying on either.

## 9. Keeping this file and the vault up to date

- When the folder structure, a module's role, a limit or a recipe changes, update this file.
- When a documented topic changes, update the Obsidian vault (see "Obsidian sync" in `CLAUDE.md`).
