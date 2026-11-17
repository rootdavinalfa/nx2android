# Material UI for the Android Front End — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the Android front end's soft, plain row panels with a Material 3 look at full panel resolution, real system-font text, and a validated folder browser instead of typed paths.

**Architecture:** All drawing stays in the immediate-mode CPU rasteriser that `gfx_vk_present.c` uploads as one panel texture: new pure-math geometry (`ui_sheet.h`), shared tokens (`ui_theme.h`), extracted canvas primitives (`ui_canvas.*`), a system-font rasteriser (`ui_text.c` via stb_truetype) and a widget/icon kit (`ui_widgets.*`). Screens keep the existing discipline — one geometry function serves drawing and hit-testing — and the existing `dm_menu_state` + `dm_save_rows` side-channel pattern; no dex, no SAF, no new permission.

**Tech Stack:** C99 (Android NDK), Vulkan overlay renderer, Python 3.14 `porter`, zlib/PNG (existing), stb_truetype (vendored).

**Spec:** `docs/superpowers/specs/2026-11-17-material-ui-screens-design.md`

## Global Constraints

- No game IDs, names or packages in core code (`tests/arch_rules.py`); comments may name a game a rule was found with.
- English everywhere; log lines for anything unimplemented or wrong start with `[RED] `.
- No `classes.dex`, no JDK/SDK at port time, no new Android permission; `mkapk.py` untouched.
- The legacy behaviour must survive: an APK with no assets still draws (pixel font, placeholder icon, buttons as today).
- The start screen's `start_screen=0` path, the container RomFS (`DM_ROMFS_CONTAINER`) and `--romfs-at` folder installs all keep working.
- Type sizes, corners and row heights stay in window-height fractions (the overlay's idiom), never dp.
- Tests: `python -m unittest discover tests` (includes `tests/arch_rules.py`).
- Device work: install as `--package org.nx2a.<name>.test`, never uninstall or overwrite the player's own install; uninstall the test build afterwards.
- Commit only when the user asks. The commit steps below are the intended messages, checked by `.githooks/commit-msg` (Conventional Commits).

## Review Focus

1. **A RomFS location picked inside the app's own files folder.** Today the copy refuses to copy into itself (`front_android.c` `romfs_location_change` checks the prefix). The browser must keep that guard and must not show ✓ for a folder it would refuse.
2. **A single-file `.nxz` RomFS.** The browser must list it, choosing it must write `DM_ROMFS_CONTAINER`, and `romfs_check` must accept a regular file only when it is really a container.
3. **An SD card or folder that disappears between browsing and Start.** The chip must turn ✗ and Start must refuse with the reason in the log, not crash or start a broken game.
4. **A device with no readable `/system/fonts/Roboto*.ttf`.** The overlay must fall back to the NXPF pack, log one `[RED] ` line, and still draw every ASCII string; never boxes for ordinary text.
5. **A very dense or 4K window.** The panel raster is capped at 1400 px wide, so text must stay legible and rows must still hit-test exactly where they are drawn.

---

## File Structure

| File | Responsibility |
|---|---|
| `nxnative/dm/android/ui_sheet.h` (new) | Pure geometry: sheet rectangle from units, row rectangles, row hit-test. No Android, no profile. |
| `nxnative/dm/android/ui_theme.h` (new) | Colour, radius and type-scale tokens. |
| `nxnative/dm/android/ui_canvas.h/.c` (new) | `ov_canvas`, `cv_*` primitives, `cv_text`, moved out of `gfx_vk_present.c` unchanged in behaviour. |
| `nxnative/dm/android/ui_text.h/.c` (new) | System-font loading (Roboto), glyph rasterising, NXPF fallback, measuring. |
| `nxnative/dm/android/ui_widgets.h/.c` (new) | Icons, switch, chip, shadow, outline, list row, primary button, section label. |
| `nxnative/dm/android/overlay_layout.h` (modify) | Row tables for the start screen and browser; keep the gamepad layout and the menu wrappers. |
| `nxnative/dm/android/gfx_vk_present.c` (modify) | Panel raster resolution, panel dispatch, the four screens' drawing. |
| `nxnative/dm/android/front_android.c` (modify) | Screen state, checks, browser listing/actions, start info. |
| `nxnative/dm/android/overlay_theme.c` (modify) | Expose asset text/image loading for the icon and `info.txt`. |
| `nxnative/dm/third_party/stb/stb_truetype.h` (new) | Vendored, unmodified. |
| `porter/pipeline.py` (modify) | Pack `assets/ui/info.txt` and `assets/ui/icon.png`. |
| `tests/test_ui_sheet.py`, `tests/test_ui_assets.py` (new) | Geometry harness; packed-asset assertions. |
| `docs/ARCHITECTURE.md` (modify) | The Android runtime row: the UI renderer's new parts. |

---

### Task 1: Sheet geometry

**Files:**
- Create: `nxnative/dm/android/ui_sheet.h`
- Test: `tests/test_ui_sheet.py`

**Interfaces:**
- Produces: `typedef struct { int units; float rowu, pad; } ov_sheet;`, `OV_SHEET_MENU`, `OV_SHEET_START`, `OV_SHEET_BROWSE`, `float ov_sheet_scale(const ov_sheet *s, float scale)`, `void ov_sheet_rect(const ov_sheet *s, float W, float H, float scale, float r[4])`, `void ov_sheet_row(const ov_sheet *s, const float p[4], int row, float r[4])`, `int ov_sheet_row_at(const ov_sheet *s, float x, float y, float W, float H, float scale)` → `-2` outside the sheet, `-1` inside its padding, else the row index. `dm_overlay_scale` is passed in, never called here.

- [ ] **Step 1: Write the failing test**

`tests/test_ui_sheet.py` compiles a small C harness with the system `cc` (`cc -std=c99 -I nxnative/dm/android`) and asserts:
- with `units=8, rowu=0.115f, pad=0.03f, W=1920, H=1080, scale=2.0f`: `r[3] == 0.92f * 1080` (±0.5), `r[2] == 0.95f * 1080 * fit` where `fit = 0.92f / (8*0.115f + 0.06f)`, and `r[0]` centres it;
- `ov_sheet_row(p, 0, r)` starts at `p[1] + 0.03f*unit` and every row is the same height;
- for each row, `ov_sheet_row_at(centre x, centre y) == row`, and `(r[0] - 1, centre y) == -2`;
- `units=10` with `H=1080` gives a row height of `1080 * 0.115f * 0.92f / (10*0.115f + 0.06f)` (±0.5);
- a `W` so narrow that the width clamp applies (`W=600, H=1080`) yields `r[2] == 0.96f * W`.

- [ ] **Step 2: Run it to make sure it fails**

Run: `python -m unittest tests.test_ui_sheet -v`
Expected: FAIL — `nxnative/dm/android/ui_sheet.h` not found.

- [ ] **Step 3: Implement `ui_sheet.h`**

`ov_sheet_scale = fminf(scale, 0.92f / (s->units * s->rowu + 2 * s->pad))`; height as in `ov_menu_rect` today; width `OV_MENU_W * H * s` clamped to `0.96f * W`; centred. Row rects use a unit `p[3] / (units * rowu + 2 * pad)`, exactly as `ov_menu_rowrect` does now. Include only `<math.h>` and `<stdint.h>`.

- [ ] **Step 4: Run it to make sure it passes**

Run: `python -m unittest tests.test_ui_sheet -v`
Expected: PASS.

- [ ] **Step 5: Commit**

```bash
git add nxnative/dm/android/ui_sheet.h tests/test_ui_sheet.py
git commit -m "feat(android): one sheet geometry for every front-end panel"
```

---

### Task 2: Packed UI assets (`info.txt`, game icon)

**Files:**
- Modify: `porter/pipeline.py` (the `ui_font()` / `theme()` helpers near line 809 and the `mkapk.py` argument list near line 783)
- Test: `tests/test_ui_assets.py`

**Interfaces:**
- Produces: `Port.ui_assets(self) -> list[str]` returning `['--asset', 'ui/info.txt=<aw>/ui/info.txt', '--asset', 'ui/icon.png=<aw>/icon.png']` (`icon.png` only when `self.icon()` produced it); the file `ui/info.txt` holds `name=<app name>` and `version=<display version>`.
- Consumes: `self.icon()` (already writes `<aw>/icon.png`), `self.app_name`, `self.display`.

- [ ] **Step 1: Write the failing test**

`tests/test_ui_assets.py`: build `ui_assets`-shaped arguments against a temp directory with a fake `icon.png`, run `mkapk.py --asset ui/info.txt=… --asset ui/icon.png=…`, then read the ZIP and assert `assets/ui/info.txt` exists with exactly two lines (`name=`, `version=`), `assets/ui/icon.png` exists, and that omitting the icon argument leaves no `assets/ui/icon.png` in the archive. Follow `test_apk_assets`'s existing helper style (`tests/test_porter.py:105`).

- [ ] **Step 2: Run it to make sure it fails**

Run: `python -m unittest tests.test_ui_assets -v`
Expected: FAIL — the helper is missing.

- [ ] **Step 3: Implement**

Add `ui_assets()`, write `info.txt` into `self.aw / 'ui'` before `mkapk.py` runs, and append the list beside `self.theme() + self.ui_font()` in the command.

- [ ] **Step 4: Run it to make sure it passes**

Run: `python -m unittest tests.test_ui_assets tests.test_porter -v`
Expected: PASS both.

- [ ] **Step 5: Commit**

```bash
git add porter/pipeline.py tests/test_ui_assets.py
git commit -m "feat(porter): pack the front end's game name, version and icon"
```

---

### Task 3: Full-resolution panel, extracted canvas, tokens

**Files:**
- Create: `nxnative/dm/android/ui_canvas.h`, `nxnative/dm/android/ui_canvas.c`, `nxnative/dm/android/ui_theme.h`
- Modify: `nxnative/dm/android/gfx_vk_present.c` (the `ov_canvas`/`cv_*`/`C_*` block, `ov_alloc`'s panel sizing ~line 797, `ov_panel`), `nxnative/dm/android/overlay_layout.h` (menu wrappers)

**Interfaces:**
- Produces: `ui_canvas.h` with `typedef struct { uint8_t *px; uint32_t stride, x0, y0, w, h; } ov_canvas;`, every existing `cv_*` verbatim, `const uint8_t *dm_overlay_font(void);`, and `cv_text(const ov_canvas *, float x, float cy, const char *s, int cap_px, const uint8_t c[4])` + `float cv_text_w(const char *s, int cap_px)` — **cap height in pixels, not integer scale**.
- `ui_theme.h` defines the tokens from the spec: `UI_SURFACE`, `UI_CONTAINER`, `UI_OUTLINE`, `UI_ON`, `UI_ON_VARIANT`, `UI_ACCENT`, `UI_ERROR` (`uint8_t[4]`), `UI_R_SHEET 0.06f`, `UI_R_ROW 0.02f`, `UI_H_TITLE 0.034f`, `UI_H_BODY 0.022f`, `UI_H_LABEL 0.019f`.
- Consumes: `OV_SHEET_MENU` from Task 1.

- [ ] **Step 1: Extract without behaviour change**

Move the block to `ui_canvas.c`; keep `C_WHITE`/`C_ACCENT`/`C_HOT`/`C_BG`/`C_LINE`/`C_HI`/`C_DIM`/`C_OFF` as aliases of the new `UI_*` tokens so no call site changes yet. Build check: `python -m porter port --experimental <a small game>` reaches the APK stage, or `python nxnative/dm/android/build.py --game <id> --ndk tools/android-ndk-r27c --out /tmp/ui-build --lib --release` compiles.

- [ ] **Step 2: Raster at panel resolution**

In `ov_alloc`, replace `g_ov.pw = mr[2]/2 + 1` / `ph = mr[3]/2` with `pw = min(mr[2], 1400)` and the matching `ph`, keeping the existing `pw > w` clamp. Nothing else changes; the panel is uploaded on state change as today.

- [ ] **Step 3: Convert text sizes to cap pixels**

Change every `cv_text`/`cv_text_w` call site to pass a cap height in pixels: the old `scale * PF_CAP` in half-res texels becomes `scale * PF_CAP * 2` because the panel doubled in resolution (search: `rh * 0.30f / PF_CAP`, `H * 0.045f / PF_CAP`, `b[3] * 0.40f / PF_CAP`, the FPS rows). The result must look the same size on screen as before, only crisp.

- [ ] **Step 4: Run the suite**

Run: `python -m unittest discover tests`
Expected: PASS.

- [ ] **Step 5: Device check**

Install the test build (`python -m porter port --experimental --package org.nx2a.<name>.test …`), open the pause menu and the start screen: text is crisp, nothing is clipped, every row still activates where it is drawn. Log: `[RED]` lines only the pre-existing ones.

- [ ] **Step 6: Commit**

```bash
git add nxnative/dm/android/ui_canvas.h nxnative/dm/android/ui_canvas.c nxnative/dm/android/ui_theme.h nxnative/dm/android/gfx_vk_present.c nxnative/dm/android/overlay_layout.h
git commit -m "feat(android): the front end's panel rasterises at window resolution"
```

---

### Task 4: System-font text (stb_truetype + Roboto, NXPF fallback)

**Files:**
- Create: `nxnative/dm/third_party/stb/stb_truetype.h` (vendored, unmodified, with the stb licence comment), `nxnative/dm/android/ui_text.h`, `nxnative/dm/android/ui_text.c`
- Modify: `nxnative/dm/android/ui_canvas.c` (`cv_text`, `cv_text_w` call `ui_text`)
- Test: `tests/test_ui_text.py`

**Interfaces:**
- Produces: `int ui_text_open(const char *const *paths, int n)`, `void ui_text_close(void)`, `int ui_text_ready(void)`, `float ui_text_w(const char *s, int cap_px)`, `void ui_text_draw(ov_canvas *cv, float x, float cy, const char *s, int cap_px, const uint8_t c[4])`, `int ui_text_missing(const char *s)` (1 when any non-ASCII byte has no glyph in either source). Font list: `{"/system/fonts/Roboto-Regular.ttf", "/system/fonts/RobotoStatic-Regular.ttf"}` and the Medium pair.
- The module owns two stb font infos (Regular, Medium) and falls back per glyph to `pf_find(dm_overlay_font(), cp)`.

- [ ] **Step 1: Write the failing test**

`tests/test_ui_text.py` compiles `ui_text.c` plus a harness with `cc -std=c99 -I nxnative/dm/android -I nxnative/dm/third_party/stb -I nxnative/dm/android` (no NDK, no Android headers: `ui_text.c` must take the NXPF pack and the font bytes from the caller, so `dm_overlay_font()` is not referenced there). Assert:
- `ui_text_open(NULL, 0) == 0`, `ui_text_ready() == 0`, and `ui_text_w("A", 20) > 0` (the pixel pack path);
- opening with a nonexistent path returns 0 and leaves the fallback usable;
- `ui_text_missing("A") == 0` and `ui_text_missing("\xe4\xb8\xad")` matches whether the pack has U+4E2D.

- [ ] **Step 2: Run it to make sure it fails**

Run: `python -m unittest tests.test_ui_text -v`
Expected: FAIL — `ui_text.h` not found.

- [ ] **Step 3: Implement `ui_text.c`**

Load both TTFs with `stbtt_GetFontOffsetForIndex` / `stbtt_InitFont`; scale by `stbtt_ScaleForPixelHeight(cap_px / 0.7f)` so the requested value is cap height; for each codepoint try the stb font, else `pf_find`, else a drawn box. Draw coverage as `cv_blend(..., cov * alpha)`. In `cv_text`, size = `(int)lroundf(cap_px)` and advance by `ui_text_w`. Add `ui_text_open_system()` in `front_android.c`'s `ANativeActivity_onCreate` (first run only) and one `[RED] ` log line when both fonts fail.

- [ ] **Step 4: Run it to make sure it passes**

Run: `python -m unittest tests.test_ui_text -v`
Expected: PASS. Then `python -m unittest discover tests` (unchanged).

- [ ] **Step 5: Device check**

`adb shell ls /system/fonts | grep -i roboto` records the names; open the pause menu: text is Roboto, crisp, no boxes; log has no `[RED] the UI font`. Then `adb shell mv /system/fonts/Roboto-Regular.ttf` is **not** possible without root, so instead verify the fallback by building a test APK whose asset text is set aside: temporarily rename `assets/font/ui.bin` in a throwaway APK and confirm ASCII still draws (pack fallback) with the `[RED]` line.

- [ ] **Step 6: Commit**

```bash
git add nxnative/dm/third_party/stb/stb_truetype.h nxnative/dm/android/ui_text.h nxnative/dm/android/ui_text.c nxnative/dm/android/ui_canvas.c nxnative/dm/android/front_android.c tests/test_ui_text.py
git commit -m "feat(android): the overlay draws in the device's own Roboto"
```

---

### Task 5: Widget kit and icons

**Files:**
- Create: `nxnative/dm/android/ui_widgets.h`, `nxnative/dm/android/ui_widgets.c`
- Modify: `nxnative/dm/android/gfx_vk_present.c` (a `DM_UI_KIT` debug panel), `nxnative/dm/android/ui_canvas.h` (declare `cv_line` where the widgets can see it)

**Interfaces:**
- Produces: `enum { UI_ICON_NONE, UI_ICON_FOLDER, UI_ICON_SAVE, UI_ICON_PLAY, UI_ICON_DOWN, UI_ICON_UP, UI_ICON_CHEVRON, UI_ICON_CHECK, UI_ICON_CROSS, UI_ICON_PAD, UI_ICON_DISPLAY }`;
  `void cv_line(const ov_canvas *, float x0, float y0, float x1, float y1, float t, const uint8_t c[4]);`
  `void ui_shadow(const ov_canvas *, float x0, float y0, float x1, float y1, float rad);`
  `void ui_outline(const ov_canvas *, float x0, float y0, float x1, float y1, float rad, float t, const uint8_t c[4]);`
  `void ui_switch(const ov_canvas *, float x, float cy, float w, int on);`
  `void ui_icon(const ov_canvas *, int kind, float cx, float cy, float size, const uint8_t c[4]);`
  `enum { UI_TRAIL_NONE, UI_TRAIL_CHEVRON, UI_TRAIL_SWITCH, UI_TRAIL_CHECK, UI_TRAIL_CROSS, UI_TRAIL_TEXT };`
  `void ui_row(const ov_canvas *, const float r[4], int icon, const char *label, const char *value, int trail, int trail_on, int sel);`
  `void ui_primary_button(const ov_canvas *, const float r[4], const char *label, int enabled, int sel);`
  `void ui_section_label(const ov_canvas *, float x, float y, const char *s);`
- Consumes: `cv_*`, `ui_text`, tokens.

- [ ] **Step 1: Implement the kit**

Every shape uses the existing primitives; `cv_line` is a distance-to-segment `cv_blend` capsule. `ui_row` draws a 12 % state layer when `sel`, a 0.02 H radius, the icon at 0.24 of the row height, the label at `UI_H_BODY`, the value at `UI_H_LABEL` in `UI_ON_VARIANT`, and the trailing control right-aligned.

- [ ] **Step 2: Kitchen-sink panel**

Behind `getenv("DM_UI_KIT")`, `ov_panel` draws one panel containing every widget (both switch states, a chip row, every icon, a primary button, a slider, the three text roles). It is a diagnostic only; no game profile touches it.

- [ ] **Step 3: Device check**

Build once, `adb shell am start` with `DM_UI_KIT=1` added to `env.txt`, screenshot; check: no aliasing on corners, icons read at arm's length, the switch states differ, text sizes are distinct. Remove the `env.txt` line afterwards.

- [ ] **Step 4: Commit**

```bash
git add nxnative/dm/android/ui_widgets.h nxnative/dm/android/ui_widgets.c nxnative/dm/android/ui_canvas.h nxnative/dm/android/gfx_vk_present.c
git commit -m "feat(android): a Material widget kit for the overlay"
```

---

### Task 6: Start screen

**Files:**
- Modify: `nxnative/dm/android/overlay_layout.h` (start row table + `ov_start_row_at`), `nxnative/dm/android/front_android.c` (`dm_start_info`, open-time filling, key/touch over actions only), `nxnative/dm/android/gfx_vk_present.c` (`start_panel`)

**Interfaces:**
- Produces: `typedef struct { char name[64], version[32], romfs[600], save[600]; int romfs_ok, access_ok, container, missing, from_menu; } ov_start_info;` and `int dm_start_info(ov_start_info *out)` (1 when ready; a version counter rides in `dm_menu_state` bits 20–27 while the start screen is up).
- `overlay_layout.h` row table: unit spans `{1.5, 1.0, 1.2, 1.2, 1.2, 1.0, 1.0, 1.0, 0.9}` mapped to `START_*` actions with `-1` for presentational rows (title, status, hint).
- Consumes: `OV_SHEET_START`, `ui_row`, `ui_primary_button`, `ui_switch`, `ui_icon`, `dm_start_info`, `assets/ui/info.txt`, `assets/ui/icon.png`.

- [ ] **Step 1: Fill the info at open**

`start_open()` (the existing show path) reads `ui/info.txt` through the assets and `dm_asset_image("ui/icon.png", …)`, runs `romfs_check()` on `DM_ROMFS` plus `romfs_access_ok()`, and publishes the struct under a mutex. Never while the render thread waits on a lock held across I/O: fill a local struct, then swap it.
`overlay_theme.c` gains `int dm_asset_image(const char *name, uint8_t **px, int *w, int *h)` and `int dm_asset_text(const char *name, char *out, int cap)` using the existing `asset()`/`png_rgba()`.

- [ ] **Step 2: Draw the screen**

`start_panel` draws the icon card, chips, `Start game`/`Back to game`, the two setup rows with the effective folders, the two save rows, the divider + switch, and the `Ⓐ Start  Ⓑ Back` hint (theme sprites through `dm_overlay_theme` when present, text otherwise). Missing RomFS replaces the chips with an error container and makes `Retry` primary.

- [ ] **Step 3: Input**

`start_touch` / `start_key` hit-test through `ov_start_row_at`; up/down skip `-1` rows; A activates the highlighted action; B starts the game. The skip switch toggles `start_screen` and saves as today.

- [ ] **Step 4: Device check**

Open the app: name, version and icon show; a valid RomFS shows ✓; rename the RomFS folder and reopen: ✗ with the reason and `Retry` primary; the switch still makes the next start skip the screen; controller up/down skips the title and hint rows.

- [ ] **Step 5: Commit**

```bash
git add nxnative/dm/android/overlay_layout.h nxnative/dm/android/front_android.c nxnative/dm/android/gfx_vk_present.c nxnative/dm/android/overlay_theme.c
git commit -m "feat(android): a start screen that shows what it knows"
```

---

### Task 7: Pause menu restyle and the external display

**Files:**
- Modify: `nxnative/dm/android/gfx_vk_present.c` (`ov_menu_panel`, `ov_save_panel` shares the row drawing), `nxnative/dm/android/overlay_layout.h` (menu wrappers over `ov_sheet_*`), `nxnative/dm/android/java/org/nx2a/ExternalActivity.java:225-231`
- Test: device only

**Interfaces:**
- Consumes: `OV_SHEET_MENU`, `ui_row`, `ui_switch`, `ui_primary_button`, `ui_section_label`, `ui_icon`.
- Produces: `ov_menu_rect`/`ov_menu_rowrect`/`ov_menu_row_at` become one-line wrappers over `ov_sheet_*` with `OV_SHEET_MENU`, so the external display's Java rectangle and the C geometry cannot drift.

- [ ] **Step 1: Draw**

Title `Paused` in the top padding band, tabs as a segmented control, six items with leading icons and trailing controls, `Resume` as the only filled element. Section labels go in the padding above their first row.

- [ ] **Step 2: Java mirror**

Replace `7 * .115f` in `drawMenu`/`drawEditor` with `8 * .115f` (the C `OVM_ROWS` is 8 today, so the mirror currently fits 7) and note in a comment that the constant mirrors `overlay_layout.h`.

- [ ] **Step 3: Device check**

Pause menu matches the design at 16:9, 20:9 and 16:10; the external display (if available) shows the mirrored menu aligned; every row still activates in place; the slider still steps by 5 %.

- [ ] **Step 4: Commit**

```bash
git add nxnative/dm/android/gfx_vk_present.c nxnative/dm/android/overlay_layout.h nxnative/dm/android/java/org/nx2a/ExternalActivity.java
git commit -m "feat(android): the pause menu in the new front-end style"
```

---

### Task 8: Checks without side effects

**Files:**
- Modify: `nxnative/dm/android/front_android.c` (`romfs_readable` split, new checks), `nxnative/dm/android/overlay_layout.h` (declarations only if the panel needs them)

**Interfaces:**
- Produces: `int romfs_check(const char *path, char *err, int cap)` (stat + `is_container_file` + open one entry; no JNI, no UI), `int romfs_access_ok(void)` (cached result of the existing All-files-access JNI probe, refreshed at start and after the browser runs), `int dir_writable(const char *path)`, `int save_source_ok(const char *path)` (a folder with at least one regular file at its top, or a `saves/`-shaped tree).
- `romfs_readable()` becomes: `romfs_check` first (logs its own error), then the access probe, then the same settings-page behaviour.

- [ ] **Step 1: Refactor**

Move the `stat`/`is_container_file` half of `romfs_readable` into `romfs_check` verbatim; keep the permission half in `romfs_readable`. `romfs_access_ok` stores the JNI result in an atomic, `-1` when unknown.

- [ ] **Step 2: Device check (Review Focus 2 and 3)**

With a folder RomFS: chips ✓. With a `.nxz` RomFS: `romfs_check` accepts the file and the chip says so. Rename the folder while the start screen is open, press Start: the log has one `[RED] ` line with errno, the app does not start a broken game and does not exit.

- [ ] **Step 3: Commit**

```bash
git add nxnative/dm/android/front_android.c
git commit -m "refactor(android): a side-effect-free RomFS check"
```

---

### Task 9: Folder browser — state, listing, navigation

**Files:**
- Modify: `nxnative/dm/android/front_android.c` (browser state, listing, input), `nxnative/dm/android/overlay_layout.h` (`ov_brow`, row indices, `dm_browse_rows` declaration), `nxnative/dm/android/gfx_vk_present.c` (`browse_panel`, `BROWSE_ST` dispatch)

**Interfaces:**
- Produces: `enum { BROW_ROMFS, BROW_SAVE, BROW_EXPORT, BROW_IMPORT, BROW_MODES };` and
  `typedef struct { char left[256], right[64]; int style, sel, ok, dir; } ov_brow;` with `style` in `{OVB_TITLE, OVB_CRUMB, OVB_UP, OVB_ENTRY, OVB_ACTION}`;
  `int dm_browse_rows(ov_brow rows[OV_BROW_ROWS])` (`OV_BROW_ROWS 10`);
  `void browse_open(int mode)`, `void browse_back(void)`;
  state bits: `BROWSE_ST 0x20000000` (bit 29), rows version in bits 20–27, highlighted row in bits 4–7.
- Entry indices: `0` title, `1` breadcrumb, `2` up, `3..8` entries (page of 6), `9` actions.

- [ ] **Step 1: State and listing**

`browse_open(mode)` starts at `dirname(current value)` for ROMFS/SAVE, `/sdcard` for EXPORT/IMPORT; `opendir` with the mode's filter (ROMFS: dirs + `.nxz`; IMPORT: dirs only), sorted case-insensitively with folders first, 128 entries max, no dotfiles, `..` excluded (the `up` row does that). A version counter forces the panel redraw.

- [ ] **Step 2: Draw**

`browse_panel` draws the title, breadcrumb (middle-ellipsised), `up`, the six entries with folder/file icons and the ✓/amber/✗ marker, page arrows, and the `Type a path` / primary / `Cancel` row.

- [ ] **Step 3: Input**

Touch through `ov_sheet_row_at` with `OV_SHEET_BROWSE`; controller up/down over the actionable rows, A activates, B goes up a level, left/right pages. `Type a path` opens the existing keyboard dialog with the current folder prefilled and navigates to it. `New folder` creates and enters a folder.

- [ ] **Step 4: Device check**

Browse `/sdcard`, into a deep path, up, page, and back out; a CJK folder name renders (Roboto + pixel fallback); a folder with no permission shows an error line, not a crash.

- [ ] **Step 5: Commit**

```bash
git add nxnative/dm/android/front_android.c nxnative/dm/android/overlay_layout.h nxnative/dm/android/gfx_vk_present.c
git commit -m "feat(android): a folder browser for the front end"
```

---

### Task 10: Browser actions — use, copy, container

**Files:**
- Modify: `nxnative/dm/android/front_android.c` (`browse_do`, `romfs_location_change`, `save_folder_change`, `save_export_to`, `save_import_from`)

**Interfaces:**
- Consumes: `romfs_check`, `dir_writable`, `save_source_ok`.
- Produces: one action per mode, chosen by what the selected entry is and whether it already holds the target:
  ROMFS folder with `romfs_check` ✓ → use it (write `DM_ROMFS`, clear `DM_ROMFS_CONTAINER`); ROMFS folder without → `Copy RomFS here` (today's copy, prefix guard kept, confirm first); `.nxz` file → write `DM_ROMFS_CONTAINER` and clear `DM_ROMFS`; SAVE folder → `<F>/save` (or `F` when it already ends in `/save`); EXPORT → `dm_saves_export_to(F)`; IMPORT → `dm_saves_import_from(F)` then the existing confirm-and-end.

- [ ] **Step 1: Implement the actions**

Every write to `env.txt` keeps today's marker-comment style and order (`DM_ROMFS_CONTAINER` after `DM_ROMFS`, because `onCreate` lets the container win). Every failure: one `[RED] ` line with the path and errno, the old value untouched.

- [ ] **Step 2: Device check (Review Focus 1 and 2)**

- ROMFS: pick a folder below `Android/data/<app>/files` → refused, nothing copied, log explains it.
- ROMFS: pick `/sdcard/Games/<x>` with a RomFS already present → `Use this folder`, no copy, restart starts from it.
- ROMFS: pick an empty folder → `Copy RomFS here` copies once, restart works.
- Container: pick an `.nxz` → restart starts from the file; pick a folder afterwards → the container line no longer wins.
- SAVE: pick a folder, restart, play, check the save lands there; pick a folder ending in `/save` → no `/save/save`.
- EXPORT/IMPORT: export to `/sdcard/Download`, delete the app's save, import the same folder, start, save is back.

- [ ] **Step 3: Commit**

```bash
git add nxnative/dm/android/front_android.c
git commit -m "feat(android): the browser's use, copy and container actions"
```

---

### Task 11: Save picker restyle, docs, full pass

**Files:**
- Modify: `nxnative/dm/android/gfx_vk_present.c` (`ov_save_panel` on the widget kit), `docs/ARCHITECTURE.md` (the Android runtime row)

**Interfaces:**
- Consumes: everything above. `OVS_*` row semantics and `SP_PER = OVM_ROWS - 2` unchanged.

- [ ] **Step 1: Restyle the picker**

Same rows, drawn with `ui_row`/`ui_primary_button`; the confirmation is a normal row pair, not a new screen.

- [ ] **Step 2: Docs**

`docs/ARCHITECTURE.md`, Android runtime row: name the new pieces (panel raster at window resolution, `ui_sheet/ui_theme/ui_canvas/ui_text/ui_widgets`, the browser replacing typed paths, system Roboto with the NXPF fallback).

- [ ] **Step 3: Full suite**

Run: `python -m unittest discover tests`
Expected: PASS, including `arch_rules`.

- [ ] **Step 4: Device matrix**

16:9 phone, 20:9 phone, 16:10 tablet; touch and controller; opacity 20 %/80 %; `start_screen=0`; missing RomFS; container RomFS; CJK folder name; an APK without `assets/ui/icon.png`. External display: menu mirrors, start/browser show nothing. Log clean apart from intentional `[RED] ` cases.

- [ ] **Step 5: Commit**

```bash
git add nxnative/dm/android/gfx_vk_present.c docs/ARCHITECTURE.md
git commit -m "feat(android): the save picker joins the new front end; docs"
```

---

## Self-Review

- **Spec coverage:** full-resolution panel (Task 3), Roboto/NXPF text (4), tokens and clear text (3, 4), widget kit and icons incl. drawn ✓/✗ (5), start screen incl. info side channel and states (6), pause menu and external mirror (7), pure checks (8), browser listing/navigation (9), use/copy/container actions (10), save picker and docs (11). Assets at port time (2). Geometry rule (1).
- **Non-goals respected:** no Compose, no SAF, no `.zip`, no animation, no per-game accent, no new permission, no `mkapk.py` change.
- **Type consistency:** `ov_sheet_*` used by 3/6/7/9; `cv_text(cap_px)` used from 3 onward; `dm_start_info` and `dm_browse_rows` are side channels with versions in `dm_menu_state` bits 20–27, as `dm_save_rows` does; `romfs_check`/`romfs_access_ok` defined in 8 and used in 6/9/10.
- **Review Focus:** (1) Task 10 step 2, (2) Tasks 8 and 10, (3) Task 8 step 2 and Task 6 step 4, (4) Task 4 step 5, (5) Task 3 step 5 and Task 11 step 4.
- **Proportion:** tasks are sized for independent review; the plan states signatures and values, not bodies.
