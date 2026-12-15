#ifndef SWITCH_RENDER_H
#define SWITCH_RENDER_H

#include <stdbool.h>
#include "world/level.h"

void switch_render_load(const char *world_dir);

void switch_render_unload(void);

/* Snaps plate and toggle animations to the level's current cells (level start, restart, editor return). */
void switch_render_reset(const Level *level);

/* Eases plates down/up and toggle blocks up/down. Returns true on the frame a block finishes rising. */
bool switch_render_update(const Level *level, GridPos player, float dt);

/* Plate models, drawn with the opaque world. */
void switch_render_draw_plates(const Level *level);

/* A settled raised toggle block (called by draw_block_at); animating blocks are drawn by switch_render_draw_ghosts. */
void switch_render_draw_toggle(Vector3 center);

/* Lowered blocks as translucent ghosts and blocks that are moving; after the opaque pass, depth write off. */
void switch_render_draw_ghosts(const Level *level);

#endif
