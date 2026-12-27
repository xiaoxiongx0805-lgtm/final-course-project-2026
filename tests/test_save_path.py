"""Run with python tests/test_save_path.py path/to/equipment_loan.exe."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


class SavePathTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.sample = (Path(__file__).resolve().parents[1] / "data/sample-v1.txt").read_bytes()
        (self.root / "a.txt").write_bytes(self.sample)
        (self.root / "bad.txt").write_bytes(b"invalid")

    def menu(self, commands, *args):
        subprocess.run([exe, *args], cwd=self.root, input=(commands + "12\n0\n").encode(),
                       stdout=subprocess.PIPE, check=True, timeout=10)

    def test_failed_load_keeps_previous_target(self):
        self.menu("3\nZ99\nTripod\nPhoto\n1\nmissing.txt\n1\nbad.txt\n", "a.txt")
        self.assertIn(b"Z99|Tripod|Photo", (self.root / "a.txt").read_bytes())
        self.assertFalse((self.root / "missing.txt").exists())
        self.assertEqual((self.root / "bad.txt").read_bytes(), b"invalid")

    def test_no_successful_load(self):
        self.menu("", "bad.txt")
        self.menu("1\nmissing.txt\n")
        self.assertEqual((self.root / "bad.txt").read_bytes(), b"invalid")
        self.assertFalse((self.root / "missing.txt").exists())

    def test_successful_switch(self):
        (self.root / "b.txt").write_bytes(self.sample)
        self.menu("1\nb.txt\n3\nZ99\nTripod\nPhoto\n", "a.txt")
        self.assertEqual((self.root / "a.txt").read_bytes(), self.sample)
        self.assertIn(b"Z99|Tripod|Photo", (self.root / "b.txt").read_bytes())


if __name__ == "__main__":
    exe = Path(sys.argv.pop(1)).resolve()
    unittest.main()
