# Material UI for the Android start screen, pause menu and file browser — design

## Intent

The Android front end's screens are rows of text in a soft, half-resolution panel: the start screen is seven
equally-styled lines, the pause menu is eight, and every path (RomFS location, save folder, export/import folder) is
typed into the app's own on-screen keyboard. The player never sees what a choice *is* — only a verb — and finds out
a path was wrong after pressing Start.

This changes the front end's look and its path handling inside the existing immediate-mode Vulkan overlay: Material 3
visual language, crisp text at any density, a real file browser with validation. No Java, no Gradle, no new permission.

## What exists (and why it looks like this)

- The menu/start panel is rasterised at **half resolution** (`gfx_vk_present.c`: `g_ov.pw = mr[2] / 2`,
  `g_ov.ph = mr[3] / 2`, stretched back at present, ~line 665). A 1080p row is ~40 texels tall, so
  `rh * 0.30 / PF_CAP` collapses to scale 1 and every edge — text, divider, corner — is doubled and blurred.
- Text is a bitmap pack from `dm/tools/make_pixel_font.py` (`pixel_font.h`, `PF_CAP 9`, `porter/pipeline.py:17`),
  integer-scaled. It cannot follow Android density without turning blocky.
- The canvas already has antialiased SDF rounded rects, discs, rings, boxes, alpha text and `over` blending
  (`gfx_vk_present.c` `cv_*`). There is no layout engine, no line primitive and no icons.
- Row geometry and hit-testing share `overlay_layout.h` (`ov_menu_rect`, `ov_menu_rowrect`, `ov_menu_row_at`). The
  save picker is the sub-panel pattern: a flag plus version bits in `dm_menu_state`, row content through a side
  channel (`dm_save_rows`), `sp_*` input in `front_android.c`.
- Paths are typed: `ask_path()` → `front_text_input()`; the app holds `MANAGE_EXTERNAL_STORAGE`, so plain paths work.
- The external display mirrors the menu through `externalMenuState` / `externalMenuPixels` and a hardcoded 7-row
  rectangle in `ExternalActivity.java:225`.

## Goals

1. Material 3 look on the start screen, the pause menu, the save picker and a new folder browser.
2. Crisp, well-sized text on every device, without shipping a font.
3. Paths chosen by browsing, validated before use, with the effective value always visible.
4. No `classes.dex`, no JDK/SDK at port time, no new permission; `mkapk.py` untouched.
5. The in-app keyboard stays as "Type a path"; the IME bridge is unchanged.

## Non-goals

- Jetpack Compose, Kotlin, AndroidX, Gradle: the APK stays code-less by design (`apk/mkapk.py`), and Compose would
  make the JDK mandatory for every port.
- SAF / `ACTION_OPEN_DOCUMENT_TREE`: it returns a `content://` URI, and the host opens the RomFS by path.
- Device-side `.zip` import: there is no zip reader on the device (`dm_saves_import_from` takes a folder); zips stay a
  PC-side feature (`porter saves import`). The browser lists folders only.
- Animation: ripples, sliding tabs, sheets. The press/state-layer flash and the haptic tap are the feedback.
- Per-game accent colours, changes to `themes/*` or `theme_render.py`.
- The iOS front end and the PySide6 desktop GUI. TalkBack/accessibility APIs.

## Design tokens

| Token | Value | Note |
|---|---|---|
| surface | `#14141A`, alpha 236 | `C_BG` today |
| surface-container | `#1D1D24` | cards, rows |
| outline | `#3A3A44` | dividers, borders |
| on-surface | `#E6E1E5` | `C_WHITE` |
| on-surface-variant | `#A8A6B0` | `C_DIM` |
| accent | `#FF3C8E` | `C_ACCENT`, the canvas accent |
| error | `#FF5449` | `C_HOT` |
| corner: sheet / row / button | 0.06 H / 0.02 H / height/2 | window-height fractions, the code's idiom |
| state layer | white 12 % | press; the controller focus is a 2 dp accent ring |
| type: title / body / label | 0.034 H / 0.022 H / 0.019 H cap | tabular |

Sizes stay in window-height fractions, not dp: the overlay draws in window pixels and never reads density. At a
1080 px-high window: title ≈ 37 px, body ≈ 24 px, label ≈ 21 px.

## Geometry (settled after review)

One sheet per screen, all from one rule: sheet height = `min(0.92 H, units * rowu + 2 * pad)`, `pad = 0.03 H`,
`rowu = 0.115 H`, `units` per screen. The row unit therefore shrinks with the content, and the sheet never leaves
0.92 H. Panels are centred; on phones (the existing `OV_PHONE_ASPECT` test) they are bottom sheets.

| Screen | units | rows |
|---|---|---|
| pause menu | 8 (today) | tabs, 6 items, Resume |
| start screen | 10 | icon+title 1.5, status 1.0, Start 1.2, ROM 1.2, Save 1.2, Export 1.0, Import 1.0, switch 1.0, hint 0.9 |
| browser | 10 | title 1.0, breadcrumb 0.9, up 1.0, six entries 6.0, actions 1.1 |

The panel raster is sized for the tallest sheet of the current screen (10 units) and reused; only one panel texture
exists. A section label is drawn in the top padding band of the row that follows it, so no row is spent on it.

## Typography

- Vendor `stb_truetype.h` (public domain, single header) as `dm/third_party/stb/stb_truetype.h`; add
  `dm/android/ui_text.c` to rasterise glyphs on demand.
- Source: **Android's own Roboto**, trying in order `/system/fonts/Roboto-Regular.ttf`,
  `RobotoStatic-Regular.ttf`, and the same pair for Medium. A variable font is fine: stb_truetype reads the default
  instance in `glyf`. Nothing is shipped, no licence file, and the UI wears the platform typeface — the same font
  `hle_sdk16.c` already names for Android.
- Per-glyph fallback: Roboto → the existing NXPF pack (`dm_overlay_font()`) for codepoints Roboto lacks (CJK names in
  the browser) → U+FFFD box. Mixed-font strings are expected.
- No glyph cache at first: a panel has a few hundred glyphs and is rasterised only on state change. Add a per-size
  cache only if the full-panel raster exceeds ~8 ms at 1080p.
- No Roboto and no NXPF asset: today's drawing, unchanged. A `[RED]` log line names the missing font.

## Icons and markers

No new assets and no dependence on font coverage: a `ui_icon` enum drawn with the existing primitives plus one new
`cv_line` (distance-to-segment capsule, ~15 lines): folder, save, play, download, upload, chevron, check, close,
gamepad, display. ✓/✗ markers in the browser and start status are **drawn shapes**, not glyphs (Roboto's and NXPF's
coverage of U+2713/U+2717 cannot be relied on). The game icon is the one packed image (`ui/icon.png`, the PNG decoder
in `overlay_theme.c`); without it a placeholder disc with the gamepad icon.

## Screens

### Start screen

1. game icon + app label + version (from `assets/ui/info.txt`, written at port time from the values mkapk already gets);
2. status: `RomFS` ✓/✗/amber and `Save` ✓ — chips, tappable, each jumps to its row. **No RomFS size**: it needs a
   walk over up to 200k files, and the panel is drawn on the render thread. The container case shows the file name;
3. **Start game** (filled accent; `Back to game` when opened from the pause menu);
4. `ROM data location` and `Save folder`, each with the *effective* folder as supporting text and a chevron;
5. `Export save` (with the last export's name) and `Import save`;
6. divider + switch `Don't show this screen again`;
7. hint `Ⓐ Start  Ⓑ Back` using the theme pack's button sprites when present, text otherwise.

States: ready; **RomFS missing** (error container, the reason, primary `Retry`); **opened from the pause menu**
(`Back to game` primary, the existing "save first" note).
`dm_start_info(ov_start_info *out)` is a second side channel, filled once on the input thread when the screen opens
(no walking, no JNI), with a version bumped for the panel.

### Pause menu

Same items, no new settings, still 8 rows: title `Paused` in the top padding, segmented tabs, rows with leading icon,
label and trailing switch / slider / segmented control / chevron, `Resume` filled at the bottom. `dm_menu_state` item
semantics unchanged. `ExternalActivity.java`'s hardcoded 7-row rectangle becomes the same 8-row formula.

### File browser (replaces typed paths)

| Mode | Entries | ✓ means | Primary action |
|---|---|---|---|
| ROM data location | folders + `.nxz` | the folder holds a readable RomFS | `Use this folder` (✓) / `Copy RomFS here` (no ✓, confirms) / `Use this file` (.nxz → `DM_ROMFS_CONTAINER`) |
| Save folder | folders | writable | `Use this folder` |
| Export save | folders | writable | `Use this folder` |
| Import save | folders | holds save files | `Use this` |

Rows: title, breadcrumb (middle-ellipsised, not selectable), `.. up`, six entries, then `Type a path` | primary |
`Cancel`. Paging with left/right, L/R and page arrows — the save picker's interaction, no fling physics. `opendir`,
host filter, no dotfiles, folders first. `New folder` uses the existing keyboard dialog.

Paths are never nested: the stored `DM_ROMFS` may be `<x>/RomFS` and the save folder `<x>/save`, so the browser opens
at `dirname(stored)` and shows the effective folder as supporting text. Picking `F` uses `F` itself when it already
ends in `RomFS`/`save`, else `F/RomFS`, `F/save` — no new `settings.txt` key. The primary button always states what
will happen, so a multi-GB copy is never silent.

Import confirms and ends the app exactly as the save picker does today (`sp_do`); the start screen's import keeps
today's defer-to-next-start behaviour. The browser only changes how the folder is chosen.

### Validation API

- `int romfs_check(const char *path, char *err, int cap)` — pure: `stat`, `is_container_file`, open one known file.
  Split out of `romfs_readable()`, which becomes its caller.
- `int romfs_access_ok(void)` — the cached result of the All-files-access JNI check already made at start; the chip
  shows amber "needs All files access" with the existing settings-page action. `romfs_check` never calls JNI.
- `int dir_writable(const char *path)` and `int save_source_ok(const char *path)` beside it.

## Interaction rules

- Every rectangle comes from `overlay_layout.h`, and drawing and hit-testing read the same function.
- Pointer: down highlights, up on the same row activates, dragging off cancels (as `menu_touch` does today).
- Controller: up/down over actionable rows only, A activates, B backs out one level, left/right steps sliders and
  pages. An accent focus ring replaces the row highlight.
- Every activation keeps the existing `dm_haptics_android_tap()`.

## State and API

- `dm_menu_state()` keeps its 32-bit contract. The browser takes bit 29 (`BROWSE_ST`); while it is open, bits 20–27
  carry the list version and bits 4–7 the highlighted row, exactly as `OVS_ST` reuses them. No widening.
- `int dm_browse_rows(ov_brow rows[BROW_MAX])` — modelled on `dm_save_rows()`, filled from a mutex-protected struct
  in `front_android.c`: title, breadcrumb, entries with kind, page, action label.
- The external display returns **-1** while the start screen or browser is open, so nothing stale is drawn; the pause
  menu keeps mirroring with the corrected row formula.
- No new `settings.txt` keys.

## Data and build changes

- `porter/pipeline.py`: pack `--asset ui/icon.png=…` (the 256 px PNG `icon()` already writes) and
  `--asset ui/info.txt=…` (two KEY=VALUE lines: app label, version name). `ui_font_assets()` unchanged.
- `dm/android/themes/*` and `theme_render.py` unchanged. No profile key, no `arch_rules.py` change.

## Tests and verification

- `python -m unittest discover tests` — `test_porter.py` asserts a built APK carries `assets/ui/icon.png` and
  `assets/ui/info.txt`; `test_pixel_font.py` keeps passing.
- Device pass (test package `org.nx2a.<name>.test`, uninstalled afterwards): `adb shell ls /system/fonts` (Roboto
  present and its exact names) before the font task; then 16:9 phone, 20:9 phone, 16:10 tablet; touch and controller;
  opacity 20 %/80 %; missing RomFS; a container RomFS; a CJK folder name; an APK without `ui/icon.png`.
- Failure log lines start with `[RED] `.

## Risks

- stb_truetype adds CPU work when a panel redraws: target < 8 ms per full 1080p panel.
- The full-resolution panel costs ~8 MB at 1080p (two panel-sized buffers, ~24 MB at 4K), uploaded on state change
  only. Cap the panel width at 1400 px so 4K devices do not pay 4×.
- Mixed Roboto + pixel-font strings for CJK names will not look uniform. Accepted; the alternative is a 16 MB font.
- The start/browser screens do not mirror to the external display.

## Supersedes

The SAF picker parts of `docs/superpowers/plans/2026-11-16-container-and-ui-qol.md` (Part B Task 7 `pickFolder()`,
Part C Task 10 SAF mirroring) are replaced by the in-app browser. Container RomFS, the start screen and the save
folder setting as implemented stand.

## Builder calls (made here)

- one accent colour; no per-game accents;
- paging, not scrolling; no fling physics;
- Roboto Regular + Medium from the system, variable font accepted;
- no RomFS size on the start screen, no remembered folders, no `.zip` on the device;
- icons and ✓/✗ drawn, never glyphs;
- the browser opens at `dirname(current value)` and the button says what it will do.
