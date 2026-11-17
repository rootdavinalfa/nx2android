// Android port: one sheet geometry for every front-end panel (the pause menu, the start screen, the folder browser).
// A panel's rows are counted in row units (rowu), with pad at the top and the bottom; the sheet keeps its height at 92% of
// the window and shrinks its rows when it has more of them, so a 10-row screen and an 8-row one share one rectangle rule.
// Pure maths: no Android, no game profile, so tests/test_ui_sheet.py builds this on the computer.
#pragma once
#include <math.h>
#include <stdint.h>

typedef struct { int units; float rowu, pad; } ov_sheet;

#define OV_SHEET_W 0.95f      // width, of the window's height (the overlay sizes by height: a row is the same thickness on any shape)
#define OV_SHEET_MAXW 0.96f   // never wider than this of the window
#define OV_SHEET_FIT 0.92f    // the sheet's height, of the window's
#define OV_SHEET_ROW 0.115f   // a row's height, of the window's height, at scale 1
#define OV_SHEET_PAD 0.03f    // the padding above the first row and below the last, in row units

#define OV_SHEET_MENU ((ov_sheet){8, OV_SHEET_ROW, OV_SHEET_PAD})    // the pause menu: tabs, six items, Resume
#define OV_SHEET_START ((ov_sheet){10, OV_SHEET_ROW, OV_SHEET_PAD})  // the start screen (overlay_layout.h START_*)
#define OV_SHEET_BROWSE ((ov_sheet){10, OV_SHEET_ROW, OV_SHEET_PAD}) // the folder browser (overlay_layout.h OVB_*)

static inline float ov_sheet_scale(const ov_sheet *s, float scale) {   // the overlay's scale, fitted to this panel's height
    float fit = OV_SHEET_FIT / (s->units * s->rowu + 2 * s->pad);
    return scale < fit ? scale : fit;
}

static inline void ov_sheet_rect(const ov_sheet *s, float W, float H, float scale, float r[4]) {   // x, y, width, height in window pixels
    float sc = ov_sheet_scale(s, scale), pw = OV_SHEET_W * H * sc, ph = (s->units * s->rowu + 2 * s->pad) * H * sc;
    if (pw > W * OV_SHEET_MAXW) pw = W * OV_SHEET_MAXW;
    r[0] = (W - pw) / 2; r[1] = (H - ph) / 2; r[2] = pw; r[3] = ph;
}

static inline void ov_sheet_row(const ov_sheet *s, const float p[4], int row, float r[4]) {   // row's rectangle in the sheet p
    float u = p[3] / (s->units * s->rowu + 2 * s->pad);
    r[0] = p[0] + s->pad * u; r[1] = p[1] + (s->pad + row * s->rowu) * u; r[2] = p[2] - 2 * s->pad * u; r[3] = s->rowu * u;
}

static inline int ov_sheet_row_at(const ov_sheet *s, float x, float y, float W, float H, float scale) {   // the row under (x, y): 0..units-1, -1 the sheet's padding, -2 outside it
    float p[4], q[4]; ov_sheet_rect(s, W, H, scale, p);
    if (x < p[0] || x >= p[0] + p[2] || y < p[1] || y >= p[1] + p[3]) return -2;
    ov_sheet_row(s, p, 0, q);
    if (q[3] <= 0 || s->units <= 0) return -1;
    int i = (int)floorf((y - q[1]) / q[3]);
    return i >= 0 && i < s->units ? i : -1;
}
