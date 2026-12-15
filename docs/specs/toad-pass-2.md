# Toad pass 2: overview, internal test runner, order

Alexy (verbatim): « Lance l'entierté des points 1 à 7. Fait en sorte de ne lancer le jeu en interne plutot que sur mon
écran pour que je puisse continuer à travailler ».

This file is the entry point. Each point has its own spec:

| # | Spec | What |
|---|---|---|
| 0 | this file, section "Task 0" | Run the game hidden (no window on Alexy's screen), scripted input, screenshots, frame timing |
| 1 | `docs/specs/close-camera.md` | Close follow camera by default, toggle to the overview, level intro pull-in, Sprout silhouette |
| 2 | `docs/specs/place-not-grid.md` | Seamless tile tops, 3 extra materials per world, thick stratified island base, edge props |
| 3 | `docs/specs/sky-clouds.md` | Warm gradient visible, soft cloud sea, no cloud shadows, fewer near clouds |
| 4 | `docs/specs/enemy-burr.md` | First enemy, the Burr: grid patrol, costs a life, blocked by crates |
| 5 | `docs/specs/petals-challenges.md` | Golden petals (coin-like rows) and one bonus challenge per level |
| 6 | `docs/specs/pressure-plates.md` | Floor switches that raise and lower toggle blocks |
| 7 | `docs/specs/small-fixes-portrait.md` | Title card fade bug, portrait expressions |

Reference everywhere: Captain Toad: Treasure Tracker (`docs/references/`), and the three pillars of
`01 Concept/Principe_du_jeu_complet.md`: spatial exploration, manipulating the environment, search and discovery. No
jump, no fall. Everything stays original (no Nintendo shapes, names or assets).

## Solver location (coordinator note)

A parallel task moves the BFS solver from `tests/test_movement.c` to `src/world/solver.c` (+ `solver.h`), used by
`make test` and by the CLI `tools/level_solver/` (JSON: solution, states, lotus reachability, deadlocks).
**Every solver change in these specs targets `src/world/solver.c`, never `tests/test_movement.c`, and keeps the CLI JSON
in sync** (new fields listed in each spec). If the extraction has not landed when a task starts, wait for it or do the
extraction first; do not fork the solver. New level characters (materials, props, petals, enemies, plates, toggle
blocks) are parsed by `level_parse` in `src/world/level.c`, so the solver and the CLI accept them with no extra work.

## Task 0 (codeur, first): internal runner, nothing on Alexy's screen

### Decision

The game runs in a **hidden window** (`FLAG_WINDOW_HIDDEN`) on the real Intel GPU, input is injected with raylib's
**automation events** (`PlayAutomationEvent`), and screenshots are read from the back buffer. Proven in a throwaway
prototype on the target machine (scratchpad, not in the repo):
- hidden 1920x1080 window: rendering to the default framebuffer and to a `RenderTexture` both work; `LoadImageFromScreen`
  returns the drawn frame (checked pixel values);
- `PlayAutomationEvent` with type `2` (key down) then `1` (key up) gives `IsKeyDown`/`IsKeyPressed`/`IsKeyReleased`
  exactly like a real key, frame by frame. The type enum is private to raylib's `rcore.c`: define
  `#define AUTOMATION_KEY_UP 1` / `AUTOMATION_KEY_DOWN 2` with a comment pointing to raylib's `AutomationEventType`.
- hidden window has no vsync: a 400-cube test scene ran at 600 FPS, so frame time is measurable without the 60 Hz cap.

Rejected: Xvfb (not installed, needs root), Xephyr (opens a window on Alexy's screen), X events from `play.py`
(need a visible, focused window). Rewriting the 49 input call sites behind a wrapper: not needed, automation events
inject below them.

### Codeur tasks

1. `src/core/script.c` / `script.h` (new, add to `SRC` in the Makefile). Steps, one per line, same verbs as `play.py`:
   `key NAME`, `hold NAME[+NAME...] SECONDS`, `wait SECONDS`, `shot NAME`, `burst NAME COUNT DELAY`, plus
   `perf SECONDS` (frame-time measurement) and `quit`. Key names: `a`-`z`, `0`-`9`, `Return`, `Escape`, `space`, `Tab`,
   `BackSpace`, `Left`, `Right`, `Up`, `Down`, `F2`, `c` etc. They are raylib key codes, so letters are **QWERTY physical**
   (forward = `w`, whatever Alexy's layout). Unknown name or verb: log and exit with status 2.
   - `script_update()` at the start of each frame: advances time with `GetFrameTime()`, sends down/up events.
   - `script_capture()` called in `game_draw` **right before `EndDrawing()`** (after the iris), saves
     `LoadImageFromScreen()` to `OUT/NAME.png` (burst: `NAME_00.png`...).
   - `perf S`: for S seconds calls `SetTargetFPS(0)`, records each `GetFrameTime()`, then prints
     `perf: frames N avg X.XX ms p95 Y.YY ms max Z.ZZ ms` to stdout and restores 60.
   - At the end of the script (or `quit`), set `game.quit = true`.
2. `src/main.c`: options `--hidden` (adds `FLAG_WINDOW_HIDDEN`, keeps vsync hint off), `--size WxH` (window size,
   default 1280x720; use `1920x1080` for perf), `--script FILE`, `--out DIR` (default `tools/out`). They combine with
   `--level` / `--map`; argument parsing must accept them in any order (today `--level` needs `argc == 4`: fix that).
   In `--script` mode, do not write `settings.dat` / `progress.dat` (`settings_save` / `progress_save` become no-ops
   behind a flag set by `main`), so a run never touches Alexy's save.
3. `tools/play.py`: new default mode `--internal`: writes the steps to a temp file and runs
   `./diorama --hidden --script TMP --out OUT [--level W L | --map W] [--size WxH]`, prints the perf lines. The current
   X11 mode stays available as `--window`. Update `tools/README.md` (QWERTY letters in internal mode).
4. Check: `uv run tools/play.py --level 1 3 --size 1920x1080 "wait 3" "shot start" "hold w 0.8" "shot walk" "perf 10"`
   produces two non-black PNGs and a perf line, and no window appears.

Budget for every later spec: at 1920x1080 hidden, `perf 10` on world 1 level 3, world 2 level 8 and the world 1 map:
**avg ≤ 12 ms, p95 ≤ 16 ms** (60 FPS with headroom). Record the baseline before task 1 starts, in the commit message
notes for the coordinator.

## Order

Codeur (one agent, sequential, because points 2, 4, 5 and 6 all touch `Level`, `level.c`, the editor and the solver):

1. Task 0 (runner).
2. Point 7 (title card fix, portrait expression API): small, unblocks the HUD work.
3. Point 3 (sky): shader sky mode, remove the dome.
4. Point 1 (camera).
5. Point 2 (materials, base, props, seamless tops).
6. Point 6 (plates and toggle blocks).
7. Point 4 (Burr enemy).
8. Point 5 (petals and challenges; the `nohit`/`pushes`/`cranks` challenges need 4 and 6 done).

Level-designer (in parallel with the codeur from the start):

- **A. Assets, any time** (no code needed): cloud sea, block materials, props, Burr, plate and toggle block, petal,
  HUD icons, portrait sheets, sounds. Listed in each spec.
- **B. `.sky` edits** after codeur point 3.
- **C. Materials and props in the 12 existing levels and both maps** after codeur point 2.
- **D. New world 1 levels 5 (plates) and 6 (Burr), map entrances 5 and 6** after codeur points 6 and 4.
- **E. Petal rows in every level and `challenges.txt` for both worlds** after codeur point 5.

Assets the code loads are always optional at load time (fallback: skip the draw or use the default model, log once),
so the codeur never waits for the level-designer and vice versa.

## Done when (whole pass)

- `make` warning-free, `make test` green (solver on every level, map entrances, i18n check, new unit tests).
- `perf 10` within budget on the three scenes above, 1920x1080 hidden.
- Internal screenshots, compared with `tools/out/final/` (before) and `docs/references/`: world 1 levels 1, 3, 5, 6,
  world 2 levels 3 and 8, both maps, pause menu, victory with a challenge, a Burr hit (portrait hurt).
- Vault and `contexte.md` updated by the main conversation (table below).

## Vault notes to update (main conversation)

`02 Mécaniques/Caméra.md`, `Vies.md`, new `Ennemis - Bogue.md`, new `Interrupteurs.md`, new `Pétales et défis.md`,
`Mecaniques.md`; `04 Direction artistique/Blocs et objets.md`, `Ciel et décor.md`, `HUD et interface.md`, `Sprout.md`,
`Audio.md`; `05 Technique/Format des niveaux.md`, `Éditeur de niveaux.md`, `Outils.md`, `Tests.md`,
`Sauvegarde et paramètres.md`; `03 Mondes/Monde 1 - Prairie.md`, `Monde 2 - Banquise.md`, new
`Niveaux/Monde 1 - Niveau 5.md` and `Niveau 6.md`, plus every level note whose layout changes; `06 Production/Roadmap.md`.

## Decisions taken (worth revisiting after testing)

- Hidden-window runner instead of a virtual X server: same GPU as fullscreen, no root needed. Frame time in ms replaces
  the on-screen FPS counter for checks.
- World 1 grows to 6 levels (5 = plates, 6 = Burr). Side effect: a save that finished world 1 shows the world 2 rocket
  only after levels 5 and 6 are cleared (worlds stay reachable from the saved world). Q7 (8 levels per world) allows it.
- Enemies arrive in world 1 instead of "worlds 3 to 6" (`contexte.md` plan, not a ✅ decision): Alexy asked for one now.

## Blockers

None.
