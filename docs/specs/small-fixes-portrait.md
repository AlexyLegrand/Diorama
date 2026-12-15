# Point 7: title card fade and portrait expressions

## Goal

Alexy approved: (a) the map title plate "Prairie" appears as a grey semi-transparent box over the rocket; (b) the HUD
portrait is static; give it expressions (hurt when losing a life, happy on pickup, wave).

## Decision

### (a) Title card: cause found in the code

`ui_title_card_draw` (`src/ui/ui.c`) fades out by alpha: it draws the dark brown outline rectangle (`CARD_EDGE`) and the
cream plate (`CARD_FILL`) on top, both at the same alpha. Mid-fade, the dark rectangle shows through the translucent
cream: a grey translucent box. The tails (`CARD_TAIL_FILL`) are never faded at all. So the plate looks grey for the
0.4 s of the out phase, wherever it sits (here over the rocket).

Fix: **no alpha on stacked layers.** The out phase becomes a pop-out: scale from 1 to 0 with an ease-in-back over
`CARD_OUT_TIME`, rising by `CARD_RISE`, everything opaque, tails included. Same "plate" language as the pop-in.
Rejected: rendering the card to a texture and fading it (extra render target for a 0.4 s effect).

### (b) Portrait expressions

| Expression | When | Sheet (new unless noted) | Loop |
|---|---|---|---|
| idle | default | `sprout_portrait_idle_sheet.png` (exists) | yes |
| worried | default while `lives == 1` | `sprout_portrait_worried_sheet.png` | yes |
| happy | lotus, seed, challenge success, petal (only if nothing plays) | `sprout_portrait_happy_sheet.png` (exists) | once |
| hurt | Burr hit | `sprout_portrait_hurt_sheet.png` | once |
| wave | Sprout idle 6 s (same moment as his look-around fidget), then every 12 s idle | `sprout_portrait_wave_sheet.png` | once |

Priority: hurt > happy > wave > worried/idle. A missing sheet falls back to idle. The portrait also gets a 0.15 s
squash (scale 1.12 → 1) when an expression starts and a 3 px shake during hurt: cheap juice.

## Codeur tasks

1. `src/ui/ui.c`: title card out phase as above; tails share the scale and stay opaque. Remove the alpha path.
2. `src/ui/ui.h/.c`: replace `ui_portrait_cheer()` with
   `typedef enum { PORTRAIT_HAPPY, PORTRAIT_HURT, PORTRAIT_WAVE } PortraitShot;`
   `void ui_portrait_play(PortraitShot shot);` (respects priority, ignores lower ones while a higher plays) and
   `void ui_portrait_set_worried(bool worried);`. Update callers in `game.c`. Load the 3 new sheets (optional).
3. `src/game/game.c`: wave when `player.idle_time` crosses the fidget delay (expose `bool player_fidget_started(Player*)`
   or read `idle_time` there), worried from `g->lives == 1` each frame, hurt from point 4.
4. Check with the internal runner: `uv run tools/play.py --map 1 "wait 1.8" "burst card 8 0.1"`: no grey frame; the
   plate shrinks away opaque.

## Level-designer tasks

Sheets (task A), same format as the existing ones: horizontal strip of 256×256 frames, transparent background, rendered
from `assets/sprout/sprout.blend` with the same camera, lighting and framing as `sprout_portrait_idle_sheet.png`
(12.5 FPS):
- `assets/hud/sprout_portrait_hurt_sheet.png`: 10 frames, eyes squeezed shut (">  <"), head knocked back then recovering.
- `assets/hud/sprout_portrait_wave_sheet.png`: 18 frames, smiles and waves one arm at the viewer.
- `assets/hud/sprout_portrait_worried_sheet.png`: 24 frames loop, raised inner eyebrows, small glance left and right.
If the face needs new shape keys or eye textures in `sprout.blend`, add them without changing the game model export
(`sprout.glb` stays as is). Update `assets/hud/sprout_portrait_preview.gif` optional.

## Done when

- Burst of the map card shows no translucent grey plate at any frame.
- Internal shots: hurt portrait after a Burr hit (point 4), wave after 6 s idle, worried at one life.
- `make` warning-free, `make test` green.

## Decisions taken

- Pop-out instead of fade for the title card.
- Worried idle at one life; wave every 12 s of idling; petals trigger happy only when free.

## Blockers

None.
