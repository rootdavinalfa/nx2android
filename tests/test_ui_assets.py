"""The front end's packed assets: assets/ui/info.txt (the game's name and version) and assets/ui/icon.png.
Written by porter.pipeline.ui_assets and carried into the APK by mkapk.py --asset."""
import shutil, subprocess, sys, tempfile, unittest, zipfile
from pathlib import Path

from porter import pipeline

REPO = Path(__file__).resolve().parents[1]
PNG = b'\x89PNG\r\n\x1a\n' + b'\0' * 64


class UIAssetsTest(unittest.TestCase):
    def setUp(self):
        self.t = Path(tempfile.mkdtemp(prefix='nx2a_test_ui_'))

    def tearDown(self):
        shutil.rmtree(self.t, ignore_errors=True)

    def test_info_file_holds_the_name_and_version(self):
        pipeline.ui_assets(self.t, 'Super Mario Odyssey', '1.0.0')
        self.assertEqual((self.t / 'ui' / 'info.txt').read_text(encoding='utf-8'),
                         'name=Super Mario Odyssey\nversion=1.0.0\n')

    def test_arguments_name_the_two_assets(self):
        (self.t / 'icon.png').write_bytes(PNG)
        args = pipeline.ui_assets(self.t, 'Celeste', '1.4')
        self.assertEqual(args, ['--asset', f'ui/info.txt={self.t / "ui" / "info.txt"}',
                                '--asset', f'ui/icon.png={self.t / "icon.png"}'])

    def test_no_icon_leaves_it_out(self):
        args = pipeline.ui_assets(self.t, 'Celeste', '1.4')
        self.assertEqual(args, ['--asset', f'ui/info.txt={self.t / "ui" / "info.txt"}'])

    def test_the_apk_carries_them(self):
        (self.t / 'icon.png').write_bytes(PNG)
        so = self.t / 'libdmhost.so'; so.write_bytes(b'\x7fELF' + b'\0' * 60)
        args = pipeline.ui_assets(self.t, 'Celeste', '1.4')
        subprocess.run([sys.executable, str(REPO / 'nxnative/dm/android/apk/mkapk.py'), str(so), str(self.t / 'a.apk'),
                        str(self.t / 'k.json'), '--lib', 'dmhost'] + args, check=True, capture_output=True)
        with zipfile.ZipFile(self.t / 'a.apk') as z:
            names = sorted(n for n in z.namelist() if n.startswith('assets/ui/'))
            self.assertEqual(names, ['assets/ui/icon.png', 'assets/ui/info.txt'])
            self.assertEqual(z.read('assets/ui/info.txt'), b'name=Celeste\nversion=1.4\n')

if __name__ == '__main__':
    unittest.main()
