#ifndef SKY_H
#define SKY_H

#include "raylib.h"

/* colors: top, middle, horizon (0..1), or NULL for the defaults. */
void sky_draw_background(const Vector3 *colors);

void sky_draw_vignette(void);

#endif
