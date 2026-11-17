// Android port: what the APK carries beside its code (dm/android/overlay_theme.c): the overlay's font, the gamepad's theme and the front
// end's own images and text. A hand-made APK (or the adb shell executable) has none of them, and every reader here answers "absent".
#pragma once
#include <stdint.h>

const uint8_t *dm_overlay_font(void);   // the font pack (pixel_font.h), or the built-in Latin-1 one
int dm_asset_text(const char *name, char *out, int cap);               // 1 when the asset exists: its bytes, NUL-terminated and cut to cap
int dm_asset_image(const char *name, uint8_t **px, int *w, int *h);    // 1 when the asset is an 8-bit PNG: RGBA texels (malloc, the caller's)
