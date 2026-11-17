// Android port: the overlay's text. A system font (Roboto from /system/fonts) is rasterised with stb_truetype; a codepoint it has no
// glyph for falls back to the APK's pixel pack (pixel_font.h, CJK names in the file browser), and no font at all falls back to the pack
// alone, which is how the overlay drew before. Sizes are cap heights in pixels: the caller knows the window, this module only the glyphs.
#pragma once
#include <stdint.h>
#include "ui_canvas.h"

enum { UI_TEXT_REGULAR, UI_TEXT_MEDIUM };

int ui_text_open(const char *const *regular, int nregular, const char *const *medium, int nmedium);   // 1 when a font loaded; the list is tried in order
void ui_text_close(void);
void ui_text_set_pack(const uint8_t *pack);   // the APK's pack (dm_overlay_font()): the fallback, and the only source without a font
int ui_text_ready(void);                      // 1 when a system font is loaded
int ui_text_missing(const char *s);           // 1 when some codepoint has no glyph in either source (it still draws a box)
float ui_text_w(const char *s, int cap_px, int weight);
void ui_text_draw(const ov_canvas *cv, float x, float cy, const char *s, int cap_px, int weight, const uint8_t c[4]);   // x: the left edge, cy: the text's middle
