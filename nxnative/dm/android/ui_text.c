// Android port: the overlay's text (ui_text.h). A system font through stb_truetype, the pixel pack for what it lacks; no glyph cache:
// a panel is rasterised only when its state changes, so drawing pays one stb bitmap per glyph and frees it at once.
#include "ui_text.h"
#include "pixel_font.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct { unsigned char *data; stbtt_fontinfo info; int ok; } g_face[2];   // regular, medium
static const uint8_t *g_pack;

static unsigned char *slurp(const char *path, long *n) {   // the whole file (malloc): stb keeps pointers into it
    FILE *f = fopen(path, "rb"); if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (*n = ftell(f)) <= 0 || fseek(f, 0, SEEK_SET)) { fclose(f); return NULL; }
    unsigned char *b = malloc((size_t)*n); if (!b || fread(b, 1, (size_t)*n, f) != (size_t)*n) { free(b); b = NULL; }
    fclose(f); return b;
}

static int open_list(const char *const *paths, int n, int slot) {
    for (int i = 0; i < n && paths && paths[i]; i++) {
        long len = 0; unsigned char *b = slurp(paths[i], &len);
        if (!b) continue;
        int off = stbtt_GetFontOffsetForIndex(b, 0);
        if (off >= 0 && stbtt_InitFont(&g_face[slot].info, b, off)) { g_face[slot].data = b; g_face[slot].ok = 1; return 1; }
        free(b);
    }
    return 0;
}

int ui_text_open(const char *const *regular, int nregular, const char *const *medium, int nmedium) {
    if (!open_list(regular, nregular, UI_TEXT_REGULAR)) return 0;
    if (!open_list(medium, nmedium, UI_TEXT_MEDIUM)) g_face[UI_TEXT_MEDIUM] = g_face[UI_TEXT_REGULAR];   // one weight: a title is bigger, not bolder
    return 1;
}

void ui_text_close(void) {
    if (g_face[UI_TEXT_MEDIUM].data != g_face[UI_TEXT_REGULAR].data) free(g_face[UI_TEXT_MEDIUM].data);
    free(g_face[UI_TEXT_REGULAR].data);
    memset(g_face, 0, sizeof g_face);
}

void ui_text_set_pack(const uint8_t *pack) { g_pack = pack; }
int ui_text_ready(void) { return g_face[UI_TEXT_REGULAR].ok; }

static int face_of(int weight) { return weight == UI_TEXT_MEDIUM && g_face[UI_TEXT_MEDIUM].ok ? UI_TEXT_MEDIUM : UI_TEXT_REGULAR; }
static int pf_scale(int cap_px) { int s = cap_px / PF_CAP; return s < 1 ? 1 : s; }
static int pf_advance(uint32_t cp, int cap_px) { const pf_index *p = g_pack ? pf_find(g_pack, cp) : NULL; return p ? (p->cp_adv & 0xff) * pf_scale(cap_px) : 0; }
static int pack_has(uint32_t cp) { const pf_index *p = g_pack ? pf_find(g_pack, cp) : NULL; return p && (p->cp_adv >> 8) == cp; }   // pf_find answers with U+FFFD's box for what the pack lacks

static float face_scale(int weight, int cap_px) {   // the font's own H sets the scale: its bitmap box is the cap height
    const stbtt_fontinfo *f = &g_face[face_of(weight)].info;
    int x0, y0, x1, y1; stbtt_GetGlyphBitmapBox(f, stbtt_FindGlyphIndex(f, 'H'), 1.0f, 1.0f, &x0, &y0, &x1, &y1);
    return y1 - y0 > 0 ? (float)cap_px / (float)(y1 - y0) : stbtt_ScaleForPixelHeight(f, (float)cap_px * 1.65f);
}

static int glyph_of(int weight, uint32_t cp) {   // the stb glyph index, 0 when this face has none
    int w = face_of(weight);
    return g_face[w].ok ? stbtt_FindGlyphIndex(&g_face[w].info, (int)cp) : 0;
}

int ui_text_missing(const char *s) {
    if (!s) return 0;
    while (*s) { uint32_t cp = pf_next(&s); if (!glyph_of(UI_TEXT_REGULAR, cp) && !pack_has(cp)) return 1; }
    return 0;
}

float ui_text_w(const char *s, int cap_px, int weight) {
    if (!s) return 0;
    if (!g_face[UI_TEXT_REGULAR].ok) return g_pack ? (float)(pf_width(g_pack, s) * pf_scale(cap_px)) : 0;
    int w = face_of(weight); float sc = face_scale(weight, cap_px), pen = 0; int prev = 0;
    while (*s) {
        uint32_t cp = pf_next(&s);
        int g = glyph_of(weight, cp);
        if (!g) { pen += (float)pf_advance(cp, cap_px); prev = 0; continue; }
        int adv, lsb; stbtt_GetGlyphHMetrics(&g_face[w].info, g, &adv, &lsb);
        if (prev) pen += sc * stbtt_GetGlyphKernAdvance(&g_face[w].info, prev, g);
        pen += adv * sc; prev = g;
    }
    return pen;
}

void ui_text_draw(const ov_canvas *cv, float x, float cy, const char *s, int cap_px, int weight, const uint8_t c[4]) {
    if (!s || !*s) return;
    if (!g_face[UI_TEXT_REGULAR].ok) { cv_pf_text(cv, x, cy, s, pf_scale(cap_px), c); return; }   // no system font: the pack alone, as before
    int w = face_of(weight); float sc = face_scale(weight, cap_px), pen = x, base = cy + cap_px / 2.0f; int prev = 0;
    while (*s) {
        const char *start = s; uint32_t cp = pf_next(&s);
        int g = glyph_of(weight, cp);
        if (!g) {   // a codepoint the font lacks (a CJK file name): the pack's own glyph at its nearest integer scale
            char one[8]; size_t n = (size_t)(s - start);   // no pack either: a box (pf_find's U+FFFD), never silence
            if (g_pack && n < sizeof one) { memcpy(one, start, n); one[n] = 0; cv_pf_text(cv, pen, cy, one, pf_scale(cap_px), c); }
            pen += (float)pf_advance(cp, cap_px); prev = 0; continue;
        }
        int adv, lsb; stbtt_GetGlyphHMetrics(&g_face[w].info, g, &adv, &lsb);
        if (prev) pen += sc * stbtt_GetGlyphKernAdvance(&g_face[w].info, prev, g);
        int x0, y0, x1, y1; stbtt_GetGlyphBitmapBox(&g_face[w].info, g, sc, sc, &x0, &y0, &x1, &y1);
        int gw = x1 - x0, gh = y1 - y0;
        if (gw > 0 && gh > 0) {
            unsigned char *bmp = calloc((size_t)gw * gh, 1);
            if (bmp) {
                stbtt_MakeGlyphBitmapSubpixel(&g_face[w].info, bmp, gw, gh, gw, sc, sc, 0, 0, g);
                int bx = (int)(pen + x0 + 0.5f), by = (int)(base + y0 + 0.5f);
                for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) {
                    unsigned char a = bmp[(size_t)j * gw + i];
                    if (a) cv_blend(cv, bx + i, by + j, c, a / 255.0f);
                }
                free(bmp);
            }
        }
        pen += adv * sc; prev = g;
    }
}
