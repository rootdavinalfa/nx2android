// Android port: the front end's widgets, drawn with the colour canvas (ui_canvas.h) so every screen shares one look:
// a list row with a leading icon and a trailing control, a filled button, a switch, a status chip, and the drawn icon set.
// No assets: the icons are shapes, and a check mark is a check mark whatever the font covers.
#pragma once
#include "ui_canvas.h"

enum { UI_ICON_NONE, UI_ICON_FOLDER, UI_ICON_SAVE, UI_ICON_PLAY, UI_ICON_DOWN, UI_ICON_UP, UI_ICON_CHEVRON, UI_ICON_CHECK, UI_ICON_CROSS, UI_ICON_PAD, UI_ICON_DISPLAY };
enum { UI_TRAIL_NONE, UI_TRAIL_CHEVRON, UI_TRAIL_SWITCH, UI_TRAIL_CHECK, UI_TRAIL_CROSS, UI_TRAIL_TEXT };
enum { UI_OK, UI_WARN, UI_NONE };   // a chip's state

void cv_line(const ov_canvas *cv, float x0, float y0, float x1, float y1, float t, const uint8_t c[4]);
void ui_shadow(const ov_canvas *cv, float x0, float y0, float x1, float y1, float rad);
void ui_outline(const ov_canvas *cv, float x0, float y0, float x1, float y1, float rad, float t, const uint8_t c[4]);
void ui_switch(const ov_canvas *cv, float x, float cy, float w, int on);
float ui_chip_w(const char *label, float h);   // a chip's width, so a row of them can be laid out
void ui_chip(const ov_canvas *cv, float x, float cy, float h, const char *label, int state);
void ui_icon(const ov_canvas *cv, int kind, float cx, float cy, float size, const uint8_t c[4]);
void ui_row(const ov_canvas *cv, const float r[4], int icon, const char *label, const char *value, int trail, int trail_on, int sel);
void ui_primary_button(const ov_canvas *cv, const float r[4], const char *label, int enabled, int sel);
void ui_section_label(const ov_canvas *cv, float x, float cy, int cap_px, const char *s);
