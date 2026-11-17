"""The front end's sheet geometry (nxnative/dm/android/ui_sheet.h): one rule for every panel.
Compiles a tiny harness with the system C compiler; ui_sheet.h is pure maths, so no NDK is needed."""
import shutil, subprocess, tempfile, unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
ANDROID = REPO / 'nxnative' / 'dm' / 'android'

HARNESS = r'''
#include <stdio.h>
#include "ui_sheet.h"
int main(void) {
    ov_sheet menu = OV_SHEET_MENU, tall = OV_SHEET_START;
    float p[4], r[4], q[4];
    ov_sheet_rect(&menu, 1920, 1080, 2.0f, p);
    printf("menu.x=%f menu.y=%f menu.w=%f menu.h=%f\n", p[0], p[1], p[2], p[3]);
    ov_sheet_row(&menu, p, 0, q);
    printf("row0.y=%f row0.h=%f\n", q[1], q[3]);
    ov_sheet_row(&menu, p, 1, r);
    printf("row1.y=%f row1.h=%f\n", r[1], r[3]);
    ov_sheet_row(&menu, p, 1, r);
    printf("hit1=%d\n", ov_sheet_row_at(&menu, p[0] + p[2] / 2, r[1] + r[3] / 2, 1920, 1080, 2.0f));
    ov_sheet_row(&menu, p, OV_SHEET_MENU.units - 1, r);
    printf("hitlast=%d\n", ov_sheet_row_at(&menu, p[0] + p[2] / 2, r[1] + r[3] / 2, 1920, 1080, 2.0f));
    printf("off=%d\n", ov_sheet_row_at(&menu, p[0] - 1, p[1] + p[3] / 2, 1920, 1080, 2.0f));
    printf("pad=%d\n", ov_sheet_row_at(&menu, p[0] + p[2] / 2, p[1] + 1, 1920, 1080, 2.0f));
    ov_sheet_rect(&tall, 1920, 1080, 2.0f, p);
    ov_sheet_row(&tall, p, 0, q);
    printf("tall.h=%f tall.rowh=%f\n", p[3], q[3]);
    ov_sheet_rect(&menu, 600, 1080, 2.0f, p);
    printf("narrow.x=%f narrow.w=%f\n", p[0], p[2]);
    return 0;
}
'''

def harness():
    cc = shutil.which('cc')
    if not cc: raise unittest.SkipTest('no system C compiler')
    with tempfile.TemporaryDirectory() as t:
        src, exe = Path(t) / 'h.c', Path(t) / 'h'
        src.write_text(HARNESS)
        subprocess.run([cc, '-std=c99', '-I', str(ANDROID), '-o', str(exe), str(src), '-lm'], check=True)
        out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout
    v = {}
    for line in out.splitlines():
        for pair in line.split():
            k, _, n = pair.partition('='); v[k] = float(n)
    return v

class SheetTest(unittest.TestCase):
    def setUp(self):
        self.v = harness()

    def test_menu_sheet_fits_and_centres(self):
        fit = 0.92 / (8 * 0.115 + 0.06)
        self.assertAlmostEqual(self.v['menu.h'], 0.92 * 1080, delta=0.5)
        self.assertAlmostEqual(self.v['menu.w'], 0.95 * 1080 * fit, delta=0.5)
        self.assertAlmostEqual(self.v['menu.x'], (1920 - self.v['menu.w']) / 2, delta=0.5)

    def test_rows_partition_the_sheet(self):
        unit = self.v['menu.h'] / (8 * 0.115 + 0.06)
        self.assertAlmostEqual(self.v['row0.y'], self.v['menu.y'] + 0.03 * unit, delta=0.5)
        self.assertAlmostEqual(self.v['row1.y'] - self.v['row0.y'], self.v['row0.h'], delta=0.01)

    def test_hit_test_finds_the_row_it_drew(self):
        self.assertEqual(self.v['hit1'], 1)
        self.assertEqual(self.v['hitlast'], 7)
        self.assertEqual(self.v['off'], -2)
        self.assertEqual(self.v['pad'], -1)

    def test_taller_sheet_shrinks_the_row(self):
        self.assertAlmostEqual(self.v['tall.rowh'], 1080 * 0.115 * 0.92 / (10 * 0.115 + 0.06), delta=0.5)

    def test_narrow_window_clamps_the_width(self):
        self.assertAlmostEqual(self.v['narrow.w'], 0.96 * 600, delta=0.5)
        self.assertAlmostEqual(self.v['narrow.x'], (600 - self.v['narrow.w']) / 2, delta=0.5)

if __name__ == '__main__':
    unittest.main()
