// Android port: one sheet geometry for every front-end panel (the pause menu, the start screen, the folder browser).
// There is exactly one sheet: 92% of the window's height, cut into a grid of 10 row units with a padding band around them. A panel is a
// set of spans on that grid, so the panel texture, the drawing and the hit-testing can never disagree about where a row is.
// Pure maths: no Android, no game profile, so tests/test_ui_sheet.py builds this on the computer.
#pragma once
#include <math.h>
#include <stdint.h>

typedef struct { float at, h; } ov_span;   // a row: where it starts and how tall, in row units

#define OV_SHEET_W 0.95f      // width, of the window's height (the overlay sizes by height: a row is the same thickness on any shape)
#define OV_SHEET_MAXW 0.96f   // never wider than this of the window
#define OV_SHEET_FIT 0.92f    // the sheet's height, of the window's
#define OV_SHEET_UNITS 10     // the grid's rows: the tallest panel (the start screen, the browser) fills it
#define OV_SHEET_ROW 0.115f   // a row's height, in units
#define OV_SHEET_PAD 0.03f    // the padding above the first row and below the last, in units
#define OV_ROW(n) ((n) * OV_SHEET_ROW)   // n rows, in the units a span uses

// The screens' spans, all in units: a panel is one of these tables and nothing else. A test walks each table and fits it to the sheet.
#define OV_MENU_TITLE OV_ROW(1.4f)   // the band above the pause menu's rows: its title
#define OV_MENU_ROW OV_ROW(0.87f)    // a menu row: eight of them and the title band fit the ten
static const ov_span OV_START_SPANS[9] = {   // the start screen: header, status, primary action, ROM data, save folder, export, import, skip, hint
    {OV_ROW(0), OV_ROW(1.5f)}, {OV_ROW(1.5f), OV_ROW(1.0f)}, {OV_ROW(2.5f), OV_ROW(1.2f)}, {OV_ROW(3.7f), OV_ROW(1.2f)}, {OV_ROW(4.9f), OV_ROW(1.2f)},
    {OV_ROW(6.1f), OV_ROW(1.0f)}, {OV_ROW(7.1f), OV_ROW(1.0f)}, {OV_ROW(8.1f), OV_ROW(1.0f)}, {OV_ROW(9.1f), OV_ROW(0.9f)}};
#define OV_BROW_UP 2             // the folder browser: title, path, up one folder, a page of entries, the action row
#define OV_BROW_FIRST 3
#define OV_BROW_PER 6
#define OV_BROW_ACTION (OV_BROW_FIRST + OV_BROW_PER)
#define OV_BROW_ROWS (OV_BROW_ACTION + 1)
static const ov_span OV_BROW_SPANS[OV_BROW_ROWS] = {
    {OV_ROW(0), OV_ROW(1.0f)}, {OV_ROW(1.0f), OV_ROW(0.8f)}, {OV_ROW(1.8f), OV_ROW(1.0f)}, {OV_ROW(2.8f), OV_ROW(0.9f)}, {OV_ROW(3.7f), OV_ROW(0.9f)},
    {OV_ROW(4.6f), OV_ROW(0.9f)}, {OV_ROW(5.5f), OV_ROW(0.9f)}, {OV_ROW(6.4f), OV_ROW(0.9f)}, {OV_ROW(7.3f), OV_ROW(0.9f)}, {OV_ROW(8.2f), OV_ROW(1.2f)}};

static inline float ov_sheet_scale(float scale) {   // the overlay's scale, fitted to the tallest panel's grid
    float fit = OV_SHEET_FIT / (OV_SHEET_UNITS * OV_SHEET_ROW + 2 * OV_SHEET_PAD);
    return scale < fit ? scale : fit;
}

static inline void ov_sheet_rect(float W, float H, float scale, float r[4]) {   // x, y, width, height in window pixels
    float sc = ov_sheet_scale(scale), pw = OV_SHEET_W * H * sc, ph = (OV_SHEET_UNITS * OV_SHEET_ROW + 2 * OV_SHEET_PAD) * H * sc;
    if (pw > W * OV_SHEET_MAXW) pw = W * OV_SHEET_MAXW;
    r[0] = (W - pw) / 2; r[1] = (H - ph) / 2; r[2] = pw; r[3] = ph;
}

static inline float ov_sheet_unit(const float p[4]) { return p[3] / (OV_SHEET_UNITS * OV_SHEET_ROW + 2 * OV_SHEET_PAD); }

static inline void ov_sheet_span(const float p[4], ov_span s, float r[4]) {   // a span's rectangle inside the sheet p
    float u = ov_sheet_unit(p);
    r[0] = p[0] + OV_SHEET_PAD * u; r[1] = p[1] + (OV_SHEET_PAD + s.at) * u; r[2] = p[2] - 2 * OV_SHEET_PAD * u; r[3] = s.h * u;
}

static inline int ov_sheet_span_at(const float p[4], ov_span s, float x, float y) {   // 1 inside the span, 0 anywhere else
    float r[4]; ov_sheet_span(p, s, r);
    return x >= r[0] && x < r[0] + r[2] && y >= r[1] && y < r[1] + r[3];
}
