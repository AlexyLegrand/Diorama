#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "render/sky.h"

static const Color SKY_TOP = { 86, 136, 214, 255 };
static const Color SKY_MIDDLE = { 168, 202, 238, 255 };
static const Color SKY_HORIZON = { 247, 227, 204, 255 };
static const float SKY_MIDDLE_HEIGHT = 0.55f;
static const Color VIGNETTE_EDGE = { 40, 20, 30, 70 };
static const Color VIGNETTE_CLEAR = { 40, 20, 30, 0 };
static const float VIGNETTE_SIZE = 0.18f;

static Color to_color(Vector3 c)
{
    return (Color){ (unsigned char)(Clamp(c.x, 0.0f, 1.0f) * 255.0f + 0.5f), (unsigned char)(Clamp(c.y, 0.0f, 1.0f) * 255.0f + 0.5f),
                    (unsigned char)(Clamp(c.z, 0.0f, 1.0f) * 255.0f + 0.5f), 255 };
}

void sky_draw_background(const Vector3 *colors)
{
    Color top = colors ? to_color(colors[0]) : SKY_TOP;
    Color mid = colors ? to_color(colors[1]) : SKY_MIDDLE;
    Color horizon = colors ? to_color(colors[2]) : SKY_HORIZON;
    ClearBackground(horizon);
    rlDisableDepthMask();
    int middle = (int)(GetScreenHeight() * SKY_MIDDLE_HEIGHT);
    DrawRectangleGradientV(0, 0, GetScreenWidth(), middle, top, mid);
    DrawRectangleGradientV(0, middle, GetScreenWidth(), GetScreenHeight() - middle, mid, horizon);
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
}

void sky_draw_vignette(void)
{
    int w = GetScreenWidth();
    int h = GetScreenHeight();
    int band_x = (int)(w * VIGNETTE_SIZE);
    int band_y = (int)(h * VIGNETTE_SIZE);

    DrawRectangleGradientV(0, 0, w, band_y, VIGNETTE_EDGE, VIGNETTE_CLEAR);
    DrawRectangleGradientV(0, h - band_y, w, band_y, VIGNETTE_CLEAR, VIGNETTE_EDGE);
    DrawRectangleGradientH(0, 0, band_x, h, VIGNETTE_EDGE, VIGNETTE_CLEAR);
    DrawRectangleGradientH(w - band_x, 0, band_x, h, VIGNETTE_CLEAR, VIGNETTE_EDGE);
}
