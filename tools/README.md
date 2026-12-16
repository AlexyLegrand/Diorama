# Tools

Helpers to test the game, export models and keep assets clean. They need `uv` (already installed) and Blender.

## 1. Drive the game — `play.py`

Default (internal) mode: runs `./diorama --hidden --script ...` in a hidden window. Nothing appears on your screen,
input is injected inside the game, and `progress.dat` / `settings.dat` are neither read nor written (defaults, French).

```sh
make
uv run tools/play.py --level 1 3 --size 1920x1080 "wait 3" "shot start" "hold w 0.8" "shot walk" "perf 10"
```

| Step | Effect |
|---|---|
| `key NAME` | Press and release a key (`Return`, `Escape`, `space`, `Tab`, `w`, `Left`, `F2`...) |
| `hold NAME[+NAME...] SECONDS` | Hold one or several keys down together (`hold w+d 0.6` walks a diagonal) |
| `wait SECONDS` | Wait |
| `shot NAME` | Save one screenshot `NAME.png` |
| `burst NAME COUNT DELAY` | Save `COUNT` screenshots, `DELAY` seconds apart, to judge a movement |
| `perf SECONDS` | Uncap the frame rate and print `perf: frames N avg X ms p95 Y ms max Z ms` |

Options: `--level WORLD LEVEL`, `--map WORLD`, `--file PATH` (play any level file), `--out DIR` (default `tools/out`), `--size WxH` (default 1280x720),
`--start SECONDS` (wait before the first step, default 1).
Key names are raylib keys, so letters are QWERTY physical positions: forward is `w` whatever your layout.
Perf budget (1920x1080): avg <= 12 ms, p95 <= 16 ms on world 1 level 3, world 2 level 8, world 1 map.

The game itself accepts `--hidden --size WxH --script FILE --out DIR` (script: one step per line, same verbs, plus `quit`).

Legacy mode `--window` drives a visible window through X11 (X key names, AZERTY forward is `z`, `--keep-settings`,
the window must keep the focus). Your saves are backed up and restored around the run.

## 2. Export from Blender — `export_glb.sh` and `glb_info.py`

```sh
tools/export_glb.sh assets/sprout/sprout.blend assets/sprout/sprout.glb
tools/export_glb.sh scene.blend assets/rocket/rocket.glb RocketRig RocketMesh
python3 tools/glb_info.py assets/rocket/rocket.glb
```

- `export_glb.sh FILE.blend OUTPUT.glb [OBJECT...]` exports the named objects (and their children), or every object
  except cameras and lights, with all their actions. It then runs `glb_info.py` on the result.
- `glb_info.py` lists meshes, materials and animations with their durations, and warns when an animation was mixed
  with other actions at export (the rocket bug). It exits with status 1 on a warning.
- Blender's glTF exporter needs `numpy`: it is installed once in `tools/.deps/` (not committed).

Export one model per `.blend` scene, or name its objects explicitly, so actions from other characters are not mixed in.

The stone, brick and wood blocks are generated, not hand-edited: change `tools/make_pass2_assets.py`, then run
`PYTHONPATH=tools/.deps blender -b --python tools/make_pass2_assets.py -- materials` (`materials_w2` for world 2).
Their side courses repeat with a period of exactly 1, so stacked blocks read as one wall: keep it that way.

### Optional: Blender connector (MCP)

To let Claude edit a scene live in the Blender window:

1. Install the `blender-mcp` add-on in Blender (Edit > Preferences > Add-ons > Install, from the project's
   `addon.py`), enable it, then click "Connect to Claude" in the 3D view sidebar (N panel, BlenderMCP tab).
2. Register the server once: `claude mcp add blender -- uvx blender-mcp`
3. Restart Claude Code.

This is a third-party project: read its code before installing it.

## 3. Solve a level — `level_solver/`

Exhaustive search with the game's own movement rules: is the seed reachable, which lotus and petals, dead ends.

```sh
make solver
python3 -I tools/level_solver/solve.py levels/world_1/level_3.txt           # readable report (French)
python3 -I tools/level_solver/solve.py levels/world_1/level_3.txt --json    # JSON, saved by the level agents in reports/
```

Details: `tools/level_solver/README.md`. Validation workflow: `docs/level_validation_workflow.md`.

## 4. Free assets

See `assets/CREDITS.md`: where to find CC0 assets, and the list every third-party asset must be added to.

## 5. References

See `docs/references/`: screenshots and notes from other games. The images stay local and are not committed.
