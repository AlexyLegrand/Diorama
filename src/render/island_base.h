#ifndef ISLAND_BASE_H
#define ISLAND_BASE_H

#include "world/level.h"

#define ISLAND_BASE_DEPTH 2.5f /* how far the stratified cut goes under the y = 0 floor */

/* Draws the thick stratified base under every y = 0 ground or ice column. The mesh is rebuilt when the footprint changes. */
void island_base_draw(const Level *level);

void island_base_unload(void);

#endif
