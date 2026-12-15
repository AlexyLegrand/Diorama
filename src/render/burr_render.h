#ifndef BURR_RENDER_H
#define BURR_RENDER_H

#include <stdbool.h>

void burr_render_load(void);

void burr_render_unload(void);

/* Draws every living Burr; shadow_pass skips the floor disc. */
void burr_render_draw(bool shadow_pass);

#endif
