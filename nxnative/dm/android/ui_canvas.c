// Android port: the front end's colour canvas (gfx_vk_present.c draws the pause menu, the start screen and the browser with it).
// Straight alpha, "over" blending; every shape is antialiased by its distance to the shape, so corners and discs stay smooth at any size.
#include "ui_canvas.h"
#include "pixel_font.h"
#include "ui_text.h"

void cv_blend(const ov_canvas *cv, int x, int y, const uint8_t c[4], float cov) {
    if (x < 0 || y < 0 || (uint32_t)x >= cv->w || (uint32_t)y >= cv->h || cov <= 0) return;
    uint8_t *p = cv->px + 4 * ((size_t)(cv->y0 + y) * cv->stride + cv->x0 + x);
    float a = c[3] / 255.0f * (cov > 1 ? 1 : cov), da = p[3] / 255.0f, oa = a + da * (1 - a);
    if (oa <= 0) return;
    for (int k = 0; k < 3; k++) p[k] = (uint8_t)((c[k] * a + p[k] * da * (1 - a)) / oa + 0.5f);
    p[3] = (uint8_t)(oa * 255 + 0.5f);
}

void cv_rrect(const ov_canvas *cv, float x0, float y0, float x1, float y1, float rad, const uint8_t c[4]) {   // a filled rounded rectangle
    float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, hw = fabsf(x1 - x0) / 2, hh = fabsf(y1 - y0) / 2;
    if (rad > hw) rad = hw; if (rad > hh) rad = hh;   // a radius past half the shorter side has no shape to describe and bleeds outside the box
    float hx = hw - rad, hy = hh - rad;
    for (int y = (int)y0 - 1; y <= (int)y1 + 1; y++) for (int x = (int)x0 - 1; x <= (int)x1 + 1; x++) {
        float qx = fabsf(x + 0.5f - cx) - hx, qy = fabsf(y + 0.5f - cy) - hy, ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
        float d = sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0) - rad;
        cv_blend(cv, x, y, c, 0.5f - d);
    }
}

void cv_rring(const ov_canvas *cv, float x0, float y0, float x1, float y1, float rad, float t, const uint8_t c[4]) {
    float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, hw = fabsf(x1 - x0) / 2, hh = fabsf(y1 - y0) / 2;
    if (rad > hw) rad = hw; if (rad > hh) rad = hh;
    float hx = hw - rad, hy = hh - rad;
    for (int y = (int)y0 - 1; y <= (int)y1 + 1; y++) for (int x = (int)x0 - 1; x <= (int)x1 + 1; x++) {
        float qx = fabsf(x + 0.5f - cx) - hx, qy = fabsf(y + 0.5f - cy) - hy, ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
        float d = sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0) - rad;
        cv_blend(cv, x, y, c, fminf(0.5f - d, 0.5f + d + t));
    }
}

void cv_disc(const ov_canvas *cv, float cx, float cy, float r, const uint8_t c[4]) { cv_rrect(cv, cx - r, cy - r, cx + r, cy + r, r, c); }

void cv_ring(const ov_canvas *cv, float cx, float cy, float r, float t, const uint8_t c[4]) {
    for (int y = (int)(cy - r) - 1; y <= (int)(cy + r) + 1; y++) for (int x = (int)(cx - r) - 1; x <= (int)(cx + r) + 1; x++) {
        float d = sqrtf((x + 0.5f - cx) * (x + 0.5f - cx) + (y + 0.5f - cy) * (y + 0.5f - cy));
        cv_blend(cv, x, y, c, fminf(0.5f - (d - r), 0.5f + (d - (r - t))));
    }
}

float cv_text_w_px(const char *s, int cap_px) { const uint8_t *f = dm_overlay_font(); ui_text_set_pack(f); return ui_text_w(s, cap_px, UI_TEXT_REGULAR); }

typedef struct { const ov_canvas *cv; const uint8_t *c; } cv_ink;
static void cv_text_plot(void *u, int x, int y) { const cv_ink *k = u; cv_blend(k->cv, x, y, k->c, 1); }

void cv_text_px(const ov_canvas *cv, float x, float cy, const char *s, int cap_px, const uint8_t c[4]) {   // x: the left edge
    const uint8_t *f = dm_overlay_font(); ui_text_set_pack(f);
    ui_text_draw(cv, x, cy, s, cap_px, UI_TEXT_REGULAR, c);
}

void cv_pf_text(const ov_canvas *cv, float x, float cy, const char *s, int scale, const uint8_t c[4]) {   // the pack at exactly this scale
    cv_ink k = {cv, c}; ui_text_set_pack(dm_overlay_font());
    pf_draw(dm_overlay_font(), s, (int)(x + 0.5f), (int)(cy + PF_CAP * scale / 2.0f + 0.5f), scale, cv_text_plot, &k);
}

void cv_image(const ov_canvas *cv, float x, float y, float w, float h, int iw, int ih, const uint8_t *rgba) {   // nearest texel, straight alpha
    if (!rgba || iw < 1 || ih < 1 || w < 1 || h < 1) return;
    for (int j = (int)y; j < (int)(y + h); j++) for (int i = (int)x; i < (int)(x + w); i++) {
        int tx = (int)((i + 0.5f - x) * iw / w), ty = (int)((j + 0.5f - y) * ih / h);
        if (tx < 0 || ty < 0 || tx >= iw || ty >= ih) continue;
        const uint8_t *t = rgba + 4 * ((size_t)ty * iw + tx);
        if (t[3]) cv_blend(cv, i, j, t, t[3] / 255.0f);
    }
}
