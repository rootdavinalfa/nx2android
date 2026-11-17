"""The front end's sheet geometry (nxnative/dm/android/ui_sheet.h): one sheet, cut into a 10-unit grid, every panel a set of spans.
Compiles a tiny harness with the system C compiler; ui_sheet.h is pure maths, so no NDK is needed."""
import shutil, subprocess, tempfile, unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
ANDROID = REPO / 'nxnative' / 'dm' / 'android'

HARNESS = r'''
#include <stdio.h>
#include "ui_sheet.h"
static float unit_of(const float p[4]) { return ov_sheet_unit(p); }
int main(void) {
    float p[4], r[4], q[4];
    ov_sheet_rect(1920, 1080, 2.0f, p);
    printf("s.x=%f s.y=%f s.w=%f s.h=%f unit=%f\n", p[0], p[1], p[2], p[3], ov_sheet_unit(p));
    ov_sheet_span(p, (ov_span){0, OV_SHEET_ROW}, r);
    printf("row0.y=%f row0.h=%f\n", r[1], r[3]);
    ov_sheet_span(p, (ov_span){OV_SHEET_ROW, OV_SHEET_ROW}, q);
    printf("row1.y=%f row1.h=%f\n", q[1], q[3]);
    printf("hit0=%d hit1=%d off=%d pad=%d\n", ov_sheet_span_at(p, (ov_span){0, OV_SHEET_ROW}, p[0] + p[2] / 2, r[1] + r[3] / 2),
           ov_sheet_span_at(p, (ov_span){OV_SHEET_ROW, OV_SHEET_ROW}, p[0] + p[2] / 2, q[1] + q[3] / 2),
           ov_sheet_span_at(p, (ov_span){0, OV_SHEET_ROW}, p[0] - 1, r[1] + r[3] / 2),
           ov_sheet_span_at(p, (ov_span){0, OV_SHEET_ROW}, p[0] + p[2] / 2, p[1] + 1));
    ov_sheet_span(p, (ov_span){0.5f, 1.5f}, r);
    printf("tall.y=%f tall.h=%f\n", r[1], r[3]);
    ov_sheet_rect(600, 1080, 2.0f, p);
    printf("narrow.x=%f narrow.w=%f\n", p[0], p[2]);
    printf("fit=%f\n", ov_sheet_scale(2.0f));
    // every screen's table must live inside the sheet's padded band, in order and without overlapping
    const ov_span *tables[3] = {OV_START_SPANS, OV_BROW_SPANS, NULL};
    int counts[3] = {9, OV_BROW_ROWS, 0};
    for (int t = 0; t < 3; t++) for (int i = 0; i < counts[t]; i++) {
        ov_sheet_span(p, tables[t][i], r);
        float top = p[1] + OV_SHEET_PAD * unit_of(p), bot = p[1] + p[3] - OV_SHEET_PAD * unit_of(p);
        printf("fit_%d_%d=%d\n", t, i, r[1] >= top - 0.01f && r[1] + r[3] <= bot + 0.01f);
        if (i) { ov_sheet_span(p, tables[t][i - 1], q); printf("order_%d_%d=%d\n", t, i, r[1] >= q[1] + q[3] - 0.01f); }
    }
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

    def test_one_sheet_fits_and_centres(self):
        fit = 0.92 / (10 * 0.115 + 0.06)
        self.assertAlmostEqual(self.v['s.h'], 0.92 * 1080, delta=0.5)
        self.assertAlmostEqual(self.v['s.x'], (1920 - self.v['s.w']) / 2, delta=0.5)
        self.assertAlmostEqual(self.v['s.w'], 0.95 * 1080 * fit, delta=0.5)

    def test_a_span_sits_where_the_grid_says(self):
        unit = self.v['unit']
        self.assertAlmostEqual(self.v['row0.y'], self.v['s.y'] + 0.03 * unit, delta=0.5)
        self.assertAlmostEqual(self.v['row0.h'], 0.115 * unit, delta=0.5)
        self.assertAlmostEqual(self.v['row1.y'] - self.v['row0.y'], self.v['row0.h'], delta=0.01)
        self.assertAlmostEqual(self.v['tall.h'], 1.5 * unit, delta=0.5)
        self.assertAlmostEqual(self.v['tall.y'], self.v['s.y'] + (0.03 + 0.5) * unit, delta=0.5)

    def test_hit_test_finds_the_span_it_drew(self):
        self.assertEqual(self.v['hit0'], 1)
        self.assertEqual(self.v['hit1'], 1)   # each span answers for itself: a hit anywhere inside it
        self.assertEqual(self.v['off'], 0)
        self.assertEqual(self.v['pad'], 0)    # the padding band is outside every span

    def test_scale_is_capped_by_the_tallest_panel(self):
        self.assertAlmostEqual(self.v['fit'], 0.92 / (10 * 0.115 + 0.06), delta=0.0001)

    def test_every_panel_table_fits_the_sheet(self):
        for key, ok in self.v.items():
            if key.startswith('fit_'):
                self.assertEqual(ok, 1, key)
            if key.startswith('order_'):
                self.assertEqual(ok, 1, key)

    def test_narrow_window_clamps_the_width(self):
        self.assertAlmostEqual(self.v['narrow.w'], 0.96 * 600, delta=0.5)
        self.assertAlmostEqual(self.v['narrow.x'], (600 - self.v['narrow.w']) / 2, delta=0.5)

if __name__ == '__main__':
    unittest.main()
