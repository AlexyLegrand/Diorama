#ifndef SWITCHES_H
#define SWITCHES_H

#include <stdbool.h>
#include "world/level.h"

/* Pressure plates and toggle blocks. One channel per level: any pressed plate drives every toggle block.
 * Pure rules (shared by the game and the solver): the state is a function of the current positions only.
 *   plate pressed        = Sprout stands in its cell or a crate (BLOCK_CRATE cell) is in it
 *   toggle wants_solid   = raised_at_start XOR pressed
 *   toggle solid         = wants_solid ? !occupied(cell) : loaded(cell above)
 * occupied = Sprout, a crate or an extra (Burr) in the toggle cell; loaded = Sprout or a crate or an extra in the cell above.
 * A block never crushes and never drops what stands on it: it waits. */

bool switches_plate_down(const Level *level, int plate, GridPos player, const GridPos *extra, int extra_count);

bool switches_pressed(const Level *level, GridPos player);

/* Sets every toggle cell to BLOCK_TOGGLE or BLOCK_EMPTY. Returns true if a cell changed. */
bool switches_apply(Level *level, GridPos player, const GridPos *extra_occupied, int extra_count);

#endif
