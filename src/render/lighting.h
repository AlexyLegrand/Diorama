#ifndef LIGHTING_H
#define LIGHTING_H

#include <stdbool.h>
#include "raylib.h"
#include "raymath.h"
#include "world/level.h"

#define OCCUPANCY_TEXTURE_SLOT 9
#define SHADOW_TEXTURE_SLOT 10

void lighting_load(void);

void lighting_unload(void);

void lighting_apply(Model *model);

void lighting_update(Vector3 camera_position);

Vector3 lighting_sun_direction(void);

void lighting_set_level(const Level *level);

Vector3 lighting_default_fog(void);

Vector3 lighting_default_sun(void);

void lighting_set_palette(Vector3 fog, Vector3 sun);

/* Backdrop shading: no shadow lookup, wrapped diffuse, sky fog. Cloud also tints toward the fog color. */
enum { SKY_MODE_OFF, SKY_MODE_OBJECT, SKY_MODE_CLOUD };

void lighting_set_sky(int mode);

/* Specular + fresnel for ice; on only while drawing ice blocks. */
void lighting_set_gloss(bool enabled);

void lighting_set_detail(bool enabled);

/* Extra rim light (0 = none); on only while drawing a highlighted object. */
void lighting_set_rim_boost(float boost);

void lighting_set_cliff(bool enabled);

/* Cliff strata colors (top, middle, base). explicit_line also enables strata on ice sides. */
void lighting_set_strata(const Vector3 colors[3], bool explicit_line);

/* Strata used when a .sky has no "strata" line (cold: snowy world). */
const Vector3 *lighting_default_strata(bool cold);

/* Flat output color (alpha 0 = off); used for the Sprout silhouette. */
void lighting_set_flat(Vector4 color);

void lighting_set_depth_only(bool enabled);

void lighting_set_shadow(bool enabled, Matrix light_vp, unsigned int shadow_texture, int shadow_size);

#endif
