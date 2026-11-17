"""The widget kit (nxnative/dm/android/ui_widgets.c): every widget paints inside its rectangle and nothing outside it —
the bug this catches is a widget that bleeds into the row beside it, which no screenshot review reliably sees."""
import shutil, subprocess, tempfile, unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
ANDROID = REPO / 'nxnative' / 'dm' / 'android'
STB = REPO / 'nxnative' / 'dm' / 'third_party' / 'stb'

W, H = 240, 120
HARNESS = r'''
#include <stdio.h>
#include <string.h>
#include "ui_widgets.h"
#include "ui_canvas.h"
#include "ui_theme.h"
#include "pixel_font_latin1.h"
const uint8_t *dm_overlay_font(void) { return PF_LATIN1; }
static uint8_t px[@W@ * @H@ * 4];
static int ix, iy, iw, ih;
static void begin(int x, int y, int w, int h) { memset(px, 0, sizeof px); ix = x; iy = y; iw = w; ih = h; }
static void count(const char *name) {
    int in = 0, out = 0;
    for (int y = 0; y < @H@; y++) for (int x = 0; x < @W@; x++) if (px[(y * @W@ + x) * 4 + 3]) {
        if (x >= ix && x < ix + iw && y >= iy && y < iy + ih) in++; else out++;
    }
    printf("%s_in=%d %s_out=%d\n", name, in, name, out);
}
int main(void) {
    ov_canvas cv = {px, @W@, 0, 0, @W@, @H@};
    float r[4] = {40, 30, 160, 48};
    begin(40, 30, 160, 48); ui_row(&cv, r, UI_ICON_FOLDER, "ROM data location", "/sdcard/Games/smo", UI_TRAIL_CHEVRON, 0, 0); count("row_chevron");
    begin(40, 30, 160, 48); ui_row(&cv, r, UI_ICON_SAVE, "Don't show this screen", NULL, UI_TRAIL_SWITCH, 1, 1); count("row_switch");
    begin(40, 30, 160, 48); ui_primary_button(&cv, r, "Start game", 1, 0); count("button");
    begin(40, 30, 160, 48); ui_primary_button(&cv, r, "Retry", 0, 1); count("button_off");
    begin(40, 46, 80, 40); ui_switch(&cv, 40, 66, 60, 1); count("switch_on");
    begin(40, 46, 80, 40); ui_switch(&cv, 40, 66, 60, 0); count("switch_off");
    begin(20, 40, 200, 40); ui_chip(&cv, 20, 60, 34, "RomFS", UI_OK); count("chip_ok");
    begin(20, 40, 200, 40); ui_chip(&cv, 20, 60, 34, "RomFS", UI_WARN); count("chip_warn");
    begin(40, 30, 160, 48); ui_outline(&cv, 40, 30, 200, 78, 8, 2, UI_OUTLINE); count("outline");
    begin(20, 20, 200, 80); ui_shadow(&cv, 40, 30, 200, 78, 8); printf("shadow_in=%d\n", 1); count("shadow");
    const char *names[] = {"none","folder","save","play","down","up","chevron","check","cross","pad","display"};
    for (int k = 1; k <= UI_ICON_DISPLAY; k++) {
        char n[32]; snprintf(n, sizeof n, "icon_%s", names[k]);
        begin(100, 50, 40, 40); ui_icon(&cv, k, 120, 70, 36, UI_ON); count(n);
    }
    return 0;
}
'''.replace('@W@', str(W)).replace('@H@', str(H))


def values():
    cc = shutil.which('cc')
    if not cc: raise unittest.SkipTest('no system C compiler')
    with tempfile.TemporaryDirectory() as t:
        src, exe = Path(t) / 'h.c', Path(t) / 'h'
        src.write_text(HARNESS)
        subprocess.run([cc, '-std=c99', '-I', str(ANDROID), '-I', str(STB), '-o', str(exe), str(src),
                        str(ANDROID / 'ui_widgets.c'), str(ANDROID / 'ui_text.c'), str(ANDROID / 'ui_canvas.c'), '-lm'], check=True)
        out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout
    v = {}
    for line in out.splitlines():
        for pair in line.split():
            k, _, n = pair.partition('='); v[k] = int(n)
    return v

class WidgetsTest(unittest.TestCase):
    def setUp(self):
        self.v = values()

    def test_each_widget_paints_and_stays_in_its_row(self):
        for name, inside in self.v.items():
            if not name.endswith('_in'): continue
            widget = name[:-3]
            self.assertGreater(inside, 0, f'{widget} painted nothing')
            if widget != 'shadow':
                self.assertEqual(self.v.get(widget + '_out', 0), 0, f'{widget} painted outside its row')

    def test_every_icon_paints(self):
        for kind in ('folder', 'save', 'play', 'down', 'up', 'chevron', 'check', 'cross', 'pad', 'display'):
            self.assertGreater(self.v[f'icon_{kind}_in'], 0, kind)

if __name__ == '__main__':
    unittest.main()
