// Android port: the front end's colour canvas (gfx_vk_present.c uploads what it draws as one panel texture).
// Straight alpha, "over" blending, shapes antialiased by their distance; text is drawn through the overlay's font pack.
// No Vulkan and no Android here, so a host test can include it.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "ui_theme.h"
#include "overlay_theme.h"

typedef struct { uint8_t *px; uint32_t stride, x0, y0, w, h; } ov_canvas;   // a w x h window of rows `stride` texels wide, at (x0, y0)

void cv_blend(const ov_canvas *cv, int x, int y, const uint8_t c[4], float cov);
void cv_rrect(const ov_canvas *cv, float x0, float y0, float x1, float y1, float rad, const uint8_t c[4]);
void cv_disc(const ov_canvas *cv, float cx, float cy, float r, const uint8_t c[4]);
void cv_ring(const ov_canvas *cv, float cx, float cy, float r, float t, const uint8_t c[4]);
void cv_rring(const ov_canvas *cv, float x0, float y0, float x1, float y1, float rad, float t, const uint8_t c[4]);   // a rounded rectangle's outline
float cv_text_w_px(const char *s, int cap_px);   // the string's width, cap_px being a capital letter's height in pixels
void cv_text_px(const ov_canvas *cv, float x, float cy, const char *s, int cap_px, const uint8_t c[4]);   // x: the left edge, cy: the text's middle
void cv_pf_text(const ov_canvas *cv, float x, float cy, const char *s, int scale, const uint8_t c[4]);   // the font pack at an integer scale (the frame-rate counter's strip)
void cv_image(const ov_canvas *cv, float x, float y, float w, float h, int iw, int ih, const uint8_t *rgba);   // RGBA texels, scaled to the rectangle
