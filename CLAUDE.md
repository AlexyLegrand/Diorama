# Diorama

3D voxel puzzle game in C99 with raylib, inspired by Captain Toad: Treasure Tracker.

## Where things are
- `contexte.md` (French): game concept, mechanics, what is done, development plan. Read it before any non-trivial task.
- `question_answer.md` (French): design decisions and their status. Do not contradict a ✅ decision.
- `README.md`: build commands, level format, level editor, worlds.
- `tools/README.md`: `play.py` (drive the game, take screenshots), Blender export, Blender MCP.
- Alexy's own notes (ideas, future mechanics, level drafts) live in his Obsidian vault:
  `~/Downloads/Obsidian/Notes/Projets/Diorama/`

@~/Downloads/Obsidian/Notes/Projets/Diorama/00-Index.md

## Commands
- `make` builds `./diorama`. `make test` runs movement tests, the level solver and the i18n check.
- `./diorama --level WORLD LEVEL` opens a level directly.
- `uv run tools/play.py --level 1 2 "wait 2" "shot start"` takes screenshots into `tools/out/`.

## Rules
- Run the game from the project root (relative paths to `levels/` and `assets/`).
- Every on-screen text goes in `src/core/i18n.c` in French and English.
- Keep `make` warning-free and `make test` green before calling a task done.
- Never commit `.blend1` files, `tools/out/`, or images in `docs/references/`.

## Subagents
- `architecte`: technical director. Explores raylib in depth, decides the approach and writes specs in
  `docs/specs/` for the two agents below (it cannot launch them: the main conversation hands specs over). Never edits
  `src/`, `levels/` or assets.
- `level-designer`: designs levels and creates 3D assets in Blender. Never edits `src/`.
- `codeur`: implements features in C. Never edits levels, `.blend` files or assets.

## Autonomous mode
Alexy is the tester: he does not approve drafts, specs or choices. When he asks for a feature, a world or a change:
1. Run the `architecte`; it decides alone and writes the spec in `docs/specs/`.
2. Hand the spec to the `codeur` and the `level-designer` (in parallel when the spec allows), and resume them
   until their tasks are done. Pass Alexy's words verbatim when an agent needs his authority.
3. Verify yourself: `make` warning-free, `make test` green, fullscreen FPS, screenshots with `tools/play.py`.
4. Update `contexte.md` and the vault, then report what to test, the choices worth revisiting, and what to commit.
Only stop to ask Alexy when a choice would contradict a ✅ decision or an input only he has is missing.
Never commit or push: Alexy does it after testing.

## Obsidian sync
Alexy's Obsidian vault mirrors this repo: `~/Downloads/Obsidian/Notes/Projets/Diorama/`.
Before calling a task done, update the vault notes affected by the change (also when a subagent made it):

| Change in the repo | Notes to update in the vault |
|---|---|
| A mechanic (rules, sounds, model, code) | `02 Mécaniques/<mechanic>.md`, `Mecaniques.md` |
| A level or world map (`levels/`) | `Niveaux/Monde X - Niveau N.md` (plan, lotus, idea), `03 Mondes/Monde X - *.md` |
| A new world | `03 Mondes/`, `Mecaniques.md`, `00-Index.md` |
| Art direction (models, render, HUD, audio, logo) | the matching note in `04 Direction artistique/` |
| Code structure, tools, tests, build, settings | the matching note in `05 Technique/` |
| `contexte.md` plan or done items | `06 Production/Roadmap.md`, `Fait - tranche verticale du monde 1.md` |
| `question_answer.md` | `06 Production/Décisions.md`, `Questions ouvertes.md` |

Rules:
- Write the notes in French. Keep the `tags` and `source` frontmatter, and link with `[[Note name]]`.
- A new note gets a link from `00-Index.md` and from its related notes.
- New images go to `_images/` and are embedded with `![[file.png]]`.
- Never edit `Idees.md`: it is Alexy's own space.
- Do not invent: only write what is true in the repo or what Alexy said.
- End your summary with one line listing the vault notes you updated.
