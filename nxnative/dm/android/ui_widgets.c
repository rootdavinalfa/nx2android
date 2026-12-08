// Android port: the front end's widgets (ui_widgets.h). Sizes follow the row they sit in, so a screen only decides how many rows it has;
// every shape is inset a pixel from its rectangle, because the antialiasing of a rounded edge reaches one pixel past it.
#include "ui_widgets.h"
#include "ui_text.h"
#include <math.h>

void cv_line(const ov_canvas *cv, float x0, float y0, float x1, float y1, float t, const uint8_t c[4]) {   // a capsule from (x0, y0) to (x1, y1)
    float hx = x1 - x0, hy = y1 - y0, len2 = hx * hx + hy * hy, h = t / 2;
    int bx0 = (int)fminf(x0, x1) - (int)h - 1, bx1 = (int)fmaxf(x0, x1) + (int)h + 1;
    int by0 = (int)fminf(y0, y1) - (int)h - 1, by1 = (int)fmaxf(y0, y1) + (int)h + 1;
    for (int y = by0; y <= by1; y++) for (int x = bx0; x <= bx1; x++) {
        float px = x + 0.5f - x0, py = y + 0.5f - y0, u = len2 > 0 ? (px * hx + py * hy) / len2 : 0;
        u = u < 0 ? 0 : u > 1 ? 1 : u;
        float dx = px - hx * u, dy = py - hy * u;
        cv_blend(cv, x, y, c, 0.5f - (sqrtf(dx * dx + dy * dy) - h));
    }
}

void ui_shadow(const ov_canvas *cv, float x0, float y0, float x1, float y1, float rad) {   // three shells: a soft drop under a sheet
    static const uint8_t a[3] = {14, 26, 40};   // the outermost is the faintest
    for (int i = 2; i >= 0; i--) {
        float k = rad * 0.5f + (float)(2 - i) * fmaxf(1.0f, rad * 0.35f), o = k * 0.6f;
        uint8_t c[4] = {0, 0, 0, a[i]};
        cv_rrect(cv, x0 - k, y0 - k + o, x1 + k, y1 + k + o, rad + k, c);
    }
}

void ui_outline(const ov_canvas *cv, float x0, float y0, float x1, float y1, float rad, float t, const uint8_t c[4]) {
    cv_rrect(cv, x0 + 1, y0 + 1, x1 - 1, y1 - 1, rad, c);
    cv_rrect(cv, x0 + 1 + t, y0 + 1 + t, x1 - 1 - t, y1 - 1 - t, rad - t, UI_SURFACE);   // the hole: the surface behind it
}

static void pill(const ov_canvas *cv, float x0, float y0, float x1, float y1, const uint8_t c[4]) { cv_rrect(cv, x0 + 1, y0 + 1, x1 - 1, y1 - 1, (y1 - y0) / 2, c); }

void ui_switch(const ov_canvas *cv, float x, float cy, float w, int on) {
    float h = w * 0.55f, r = h / 2 - h * 0.16f;
    pill(cv, x, cy - h / 2, x + w, cy + h / 2, on ? UI_ACCENT : UI_OFF);
    cv_disc(cv, on ? x + w - h / 2 : x + h / 2, cy, r, on ? UI_ON : UI_KNOB_OFF);
}

static int text_cap_for(float h) { int c = (int)lroundf(h * 0.42f); return c < 1 ? 1 : c; }

float ui_chip_w(const char *label, float h) {
    int cap = text_cap_for(h);
    return (label && *label ? ui_text_w(label, cap, UI_TEXT_REGULAR) : 0) + h * 1.5f;   // the mark, the label and the pads
}

void ui_chip(const ov_canvas *cv, float x, float cy, float h, const char *label, int state) {
    float w = ui_chip_w(label, h);
    pill(cv, x, cy - h / 2, x + w, cy + h / 2, UI_CONTAINER);
    float mx = x + h * 0.62f;
    if (state == UI_OK) ui_icon(cv, UI_ICON_CHECK, mx, cy, h * 0.5f, UI_ACCENT);
    else if (state == UI_WARN) ui_icon(cv, UI_ICON_CROSS, mx, cy, h * 0.5f, UI_ERROR);
    if (label && *label) ui_text_draw(cv, mx + h * 0.34f, cy, label, text_cap_for(h), UI_TEXT_REGULAR, state == UI_OK ? UI_ON : UI_ON_VARIANT);
}

static void triangle(const ov_canvas *cv, float cx, float cy, float s, const uint8_t c[4]) {   // a play mark, filled
    for (int y = (int)(cy - s) - 1; y <= (int)(cy + s) + 1; y++) for (int x = (int)(cx - s) - 1; x <= (int)(cx + s) + 1; x++) {
        float u = (x + 0.5f - (cx - s)) / (2 * s), v = fabsf(y + 0.5f - cy) / s;   // u: along the triangle, v: its half width there
        if (u < 0 || u > 1) continue;
        float d = fmaxf(0, v - (1 - u)) * s;   // distance to the sloping edges, roughly
        cv_blend(cv, x, y, c, 0.5f - d);
    }
}

void ui_icon(const ov_canvas *cv, int kind, float cx, float cy, float size, const uint8_t c[4]) {
    float s = size / 2, t = fmaxf(1.0f, size * 0.11f);   // s: half the box, t: a stroke
    switch (kind) {
    case UI_ICON_FOLDER:
        cv_rrect(cv, cx - s, cy - s * 0.55f, cx - s * 0.2f, cy - s * 0.78f, s * 0.16f, c);   // the tab
        cv_rrect(cv, cx - s, cy - s * 0.6f, cx + s, cy + s * 0.62f, s * 0.22f, c);
        cv_rrect(cv, cx - s * 0.72f, cy - s * 0.24f, cx + s * 0.72f, cy + s * 0.34f, s * 0.14f, UI_SURFACE);   // its slot
        break;
    case UI_ICON_SAVE:   // a disc: the save is kept
        cv_disc(cv, cx, cy, s, c);
        cv_rrect(cv, cx - s * 0.34f, cy - s * 0.62f, cx + s * 0.34f, cy - s * 0.16f, s * 0.08f, UI_SURFACE);
        cv_disc(cv, cx, cy + s * 0.42f, s * 0.2f, UI_SURFACE);
        break;
    case UI_ICON_PLAY: triangle(cv, cx + s * 0.1f, cy, s * 0.9f, c); break;
    case UI_ICON_DOWN: case UI_ICON_UP: {
        float d = kind == UI_ICON_DOWN ? 1 : -1;
        cv_line(cv, cx, cy - s * 0.8f * d, cx, cy + s * 0.8f * d, t, c);
        cv_line(cv, cx - s * 0.55f, cy + s * 0.25f * d, cx, cy + s * 0.8f * d, t, c);
        cv_line(cv, cx + s * 0.55f, cy + s * 0.25f * d, cx, cy + s * 0.8f * d, t, c);
        break; }
    case UI_ICON_CHEVRON:
        cv_line(cv, cx - s * 0.35f, cy - s * 0.7f, cx + s * 0.35f, cy, t, c);
        cv_line(cv, cx + s * 0.35f, cy, cx - s * 0.35f, cy + s * 0.7f, t, c);
        break;
    case UI_ICON_CHECK:
        cv_line(cv, cx - s * 0.7f, cy, cx - s * 0.2f, cy + s * 0.55f, t, c);
        cv_line(cv, cx - s * 0.2f, cy + s * 0.55f, cx + s * 0.75f, cy - s * 0.6f, t, c);
        break;
    case UI_ICON_CROSS:
        cv_line(cv, cx - s * 0.6f, cy - s * 0.6f, cx + s * 0.6f, cy + s * 0.6f, t, c);
        cv_line(cv, cx + s * 0.6f, cy - s * 0.6f, cx - s * 0.6f, cy + s * 0.6f, t, c);
        break;
    case UI_ICON_PAD:   // a controller: a body and two grips
        cv_rrect(cv, cx - s, cy - s * 0.5f, cx + s, cy + s * 0.38f, s * 0.4f, c);
        cv_disc(cv, cx - s * 0.62f, cy + s * 0.55f, s * 0.36f, c);
        cv_disc(cv, cx + s * 0.62f, cy + s * 0.55f, s * 0.36f, c);
        break;
    case UI_ICON_DISPLAY:
        cv_rrect(cv, cx - s, cy - s * 0.7f, cx + s, cy + s * 0.4f, s * 0.14f, c);
        cv_line(cv, cx, cy + s * 0.4f, cx, cy + s * 0.85f, t, c);
        cv_line(cv, cx - s * 0.4f, cy + s * 0.85f, cx + s * 0.4f, cy + s * 0.85f, t, c);
        break;
    }
}

static int cap_fitting(const char *s, int cap, float room) {   // the largest cap that fits, down to 1
    while (cap > 1 && ui_text_w(s, cap, UI_TEXT_REGULAR) > room) cap--;
    return cap;
}

static void draw_fit(const ov_canvas *cv, float x, float cy, const char *s, int cap, const uint8_t c[4], float room) {
    // a label that does not fit is cut and ends in "...", never drawn past its row (a grey blob over the next row)
    if (!s || room <= 0) return;
    if (ui_text_w(s, cap, UI_TEXT_REGULAR) <= room) { ui_text_draw(cv, x, cy, s, cap, UI_TEXT_REGULAR, c); return; }
    char buf[160]; size_t n = strlen(s); if (n >= sizeof buf - 4) n = sizeof buf - 4;
    memcpy(buf, s, n); buf[n] = 0;
    while (n && ui_text_w(buf, cap, UI_TEXT_REGULAR) + ui_text_w("...", cap, UI_TEXT_REGULAR) > room) { do { n--; } while (n && ((uint8_t)buf[n] & 0xc0) == 0x80); buf[n] = 0; }
    if (!n) return;
    memcpy(buf + n, "...", 4);
    ui_text_draw(cv, x, cy, buf, cap, UI_TEXT_REGULAR, c);
}

static void row_trailing(const ov_canvas *cv, const float r[4], int trail, int on, const char *value) {
    float rh = r[3], x1 = r[0] + r[2] - rh * 0.3f, cy = r[1] + rh / 2;
    if (trail == UI_TRAIL_SWITCH) ui_switch(cv, x1 - rh * 0.85f, cy, rh * 0.85f, on);
    else if (trail == UI_TRAIL_CHEVRON) ui_icon(cv, UI_ICON_CHEVRON, x1 - rh * 0.14f, cy, rh * 0.32f, UI_ON_VARIANT);
    else if (trail == UI_TRAIL_CHECK) ui_icon(cv, UI_ICON_CHECK, x1 - rh * 0.16f, cy, rh * 0.34f, UI_ACCENT);
    else if (trail == UI_TRAIL_CROSS) ui_icon(cv, UI_ICON_CROSS, x1 - rh * 0.16f, cy, rh * 0.34f, UI_ERROR);
    else if (trail == UI_TRAIL_TEXT && value && *value) {
        int cap = cap_fitting(value, (int)lroundf(rh * 0.19f), rh * 1.6f);
        ui_text_draw(cv, x1 - ui_text_w(value, cap, UI_TEXT_REGULAR), cy, value, cap, UI_TEXT_REGULAR, UI_ON_VARIANT);
    }
}

void ui_row(const ov_canvas *cv, const float r[4], int icon, const char *label, const char *value, int trail, int trail_on, int sel) {
    float rh = r[3], pad = rh * 0.35f, cy = r[1] + rh / 2, x0 = r[0] + pad, two = value && *value && trail != UI_TRAIL_TEXT;
    if (sel) {
        cv_rrect(cv, r[0] + 1, r[1] + 1, r[0] + r[2] - 1, r[1] + r[3] - 1, rh * 0.16f, UI_STATE);
        cv_rring(cv, r[0] + 1, r[1] + 1, r[0] + r[2] - 1, r[1] + r[3] - 1, rh * 0.16f, fmaxf(1.0f, rh * 0.03f), UI_ACCENT);
    }
    if (icon != UI_ICON_NONE) { ui_icon(cv, icon, x0 + rh * 0.18f, cy, rh * 0.36f, sel ? UI_ON : UI_ON_VARIANT); x0 += rh * 0.62f; }
    float room = r[0] + r[2] - rh * 0.3f - x0 - (trail == UI_TRAIL_NONE ? 0 : rh * 1.05f);
    if (room < rh * 0.5f) room = rh * 0.5f;
    int cap = (int)lroundf(rh * 0.19f);
    draw_fit(cv, x0, two ? cy - rh * 0.13f : cy, label, cap, UI_ON, room);
    if (two) draw_fit(cv, x0, cy + rh * 0.22f, value, (int)lroundf(rh * 0.165f), UI_ON_VARIANT, room);
    row_trailing(cv, r, trail, trail_on, value);
}

void ui_primary_button(const ov_canvas *cv, const float r[4], const char *label, int enabled, int sel) {
    float rad = r[3] / 2;
    if (!enabled) { cv_rrect(cv, r[0] + 1, r[1] + 1, r[0] + r[2] - 1, r[1] + r[3] - 1, rad, UI_OFF); }
    else {
        cv_rrect(cv, r[0] + 1, r[1] + 1, r[0] + r[2] - 1, r[1] + r[3] - 1, rad, UI_ACCENT);
        if (sel) cv_rring(cv, r[0] + 2, r[1] + 2, r[0] + r[2] - 2, r[1] + r[3] - 2, rad - 2, fmaxf(1.0f, r[3] * 0.04f), UI_ON);
    }
    int cap = cap_fitting(label, (int)lroundf(r[3] * 0.34f), r[2] * 0.86f);
    ui_text_draw(cv, r[0] + (r[2] - ui_text_w(label, cap, UI_TEXT_MEDIUM)) / 2, r[1] + r[3] / 2, label, cap, UI_TEXT_MEDIUM,
                 enabled ? UI_ON : UI_ON_VARIANT);
}

void ui_section_label(const ov_canvas *cv, float x, float cy, int cap_px, const char *s) { ui_text_draw(cv, x, cy, s, cap_px, UI_TEXT_REGULAR, UI_ON_VARIANT); }
