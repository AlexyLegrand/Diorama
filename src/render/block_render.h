#ifndef BLOCK_RENDER_H
#define BLOCK_RENDER_H

#include "world/blocktype.h"
#include "world/level.h"

void block_render_load(const char *world_dir);

void block_render_unload(void);

void block_render_update(void);

void block_render_reward_collect(void);

bool block_render_reward_collected(void);

void block_render_reward_reset(void);

void block_render_set_crank_progress(float progress);

/* Cell of the crank to highlight (pulsing rim light), or NULL for none. */
void block_render_set_crank_glow(const GridPos *cell);

void block_render_draw_beam(Vector3 camera_position, Vector3 player_position);

void draw_block(int x, int y, int z, Cell cell);

/* material: render variant of a ground cell (0 default, 1 stone, 2 wood, 3 brick). */
void draw_block_material(int x, int y, int z, Cell cell, int material);

void draw_block_at(Vector3 center, Cell cell);

#endif
