"""The front end's text: system fonts through stb_truetype, with the APK's pixel pack as the fallback
(nxnative/dm/android/ui_text.c). No Android headers, no NDK: the font files and the pack come from the caller."""
import shutil, subprocess, tempfile, unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
ANDROID = REPO / 'nxnative' / 'dm' / 'android'
STB = REPO / 'nxnative' / 'dm' / 'third_party' / 'stb'

HARNESS = r'''
#include <stdio.h>
#include <string.h>
#include "ui_text.h"
#include "ui_canvas.h"
#include "pixel_font_latin1.h"

static uint8_t px[64 * 64 * 4];
const uint8_t *dm_overlay_font(void) { return PF_LATIN1; }
static int drawn(void) { for (int i = 0; i < 64 * 64 * 4; i += 4) if (px[i + 3]) return 1; return 0; }

int main(void) {
    const char *bad[] = {"/nonexistent/Roboto-Regular.ttf"};
    printf("open_bad=%d\n", ui_text_open(bad, 1, NULL, 0));
    printf("ready_bad=%d\n", ui_text_ready());
    ui_text_set_pack(PF_LATIN1);
    printf("w_A=%.1f\n", ui_text_w("A", 20, 0));
    printf("missing_A=%d\n", ui_text_missing("A"));
    printf("missing_cn=%d\n", ui_text_missing("\xe4\xb8\xad"));
    ov_canvas cv = {px, 64, 0, 0, 64, 64};
    memset(px, 0, sizeof px);
    ui_text_draw(&cv, 4, 32, "A", 20, 0, UI_ON);
    printf("drawn=%d\n", drawn());
    memset(px, 0, sizeof px);
    ui_text_draw(&cv, 4, 32, "\xe4\xb8\xad", 20, 0, UI_ON);
    printf("drawn_cn=%d\n", drawn());   /* the pack lacks it: the box it draws is a glyph too */
    return 0;
}
'''

def values():
    cc = shutil.which('cc')
    if not cc: raise unittest.SkipTest('no system C compiler')
    with tempfile.TemporaryDirectory() as t:
        src, exe = Path(t) / 'h.c', Path(t) / 'h'
        src.write_text(HARNESS)
        subprocess.run([cc, '-std=c99', '-I', str(ANDROID), '-I', str(STB), '-o', str(exe), str(src),
                        str(ANDROID / 'ui_text.c'), str(ANDROID / 'ui_canvas.c'), '-lm'], check=True)
        out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout
    return dict((k, float(v)) for k, _, v in (l.partition('=') for l in out.splitlines() if '=' in l))

class UITextTest(unittest.TestCase):
    def setUp(self):
        self.v = values()

    def test_a_font_that_does_not_load_is_reported(self):
        self.assertEqual(self.v['open_bad'], 0)
        self.assertEqual(self.v['ready_bad'], 0)

    def test_the_pack_still_measures_and_draws(self):
        self.assertGreater(self.v['w_A'], 0)
        self.assertEqual(self.v['missing_A'], 0)
        self.assertEqual(self.v['drawn'], 1)

    def test_a_codepoint_the_pack_lacks_is_reported_missing_but_still_draws_a_box(self):
        self.assertEqual(self.v['missing_cn'], 1)
        self.assertEqual(self.v['drawn_cn'], 1)

if __name__ == '__main__':
    unittest.main()
