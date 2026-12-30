"""加载失败和成功切换的菜单回归。Codex 辅助编写。
运行 python tests/test_storage_load.py build/equipment_loan.exe -v
"""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


SAMPLES = Path(__file__).resolve().parents[1] / "data/storage"


class LoadTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.valid = (SAMPLES / "valid.txt").read_bytes().replace(b"\r\n", b"\n")
        self.a = self.root / "A.txt"
        self.a.write_bytes(self.valid)
        self.b = self.root / "B.txt"

    def menu(self, commands):
        run = subprocess.run([exe, "A.txt"], cwd=self.root, check=True, timeout=10,
                             input=(commands + "0\n").encode(), stdout=subprocess.PIPE)
        return run.stdout.decode("utf-8")

    def check_rejected(self, candidate, line):
        self.b.write_bytes(candidate)
        # 先改变内存中的器材名，再加载 B。若失败时偷偷重读 A，会丢失这次修改。
        out = self.menu("4\nK02\nLamp\nPhoto\n1\nB.txt\n8\nK01\n12\n")
        self.assertIn(f"文件格式错误，第 {line} 行", out)
        self.assertIn("保存成功：A.txt", out)
        history = [row.split() for row in out.splitlines() if row.startswith(("U01 ", "U02 "))]
        self.assertEqual(history, [
            ["U01", "2024-02-28", "2024-02-29", "2024-02-29"],
            ["U02", "2024-03-01", "2024-03-02", "未归还"],
        ])
        old = "K02|拍摄灯|摄影".encode()
        self.assertIn(old, self.valid)
        self.assertEqual(self.a.read_bytes(), self.valid.replace(old, b"K02|Lamp|Photo"))
        self.assertEqual(self.b.read_bytes(), candidate)

    def test_invalid_utf8_and_controls(self):
        for name in (b"\xff", b"\x80", b"\xc0\xaf", b"\xe0\x80\x80",
                     b"\xe4\xb8", b"\xed\xa0\x80", b"\xf4\x90\x80\x80",
                     b"\xf0\x80\x80\x80", b"\xc2\x80", b"\xc2\x85", b"\xc2\x9f"):
            with self.subTest(name=name):
                self.check_rejected(self.valid.replace(b"U02", name), 7)

    def test_valid_multibyte_round_trip(self):
        candidate = self.valid.replace(b"U02", "社员𠮷é".encode())
        self.b.write_bytes(candidate)
        self.assertIn("保存成功：B.txt", self.menu("1\nB.txt\n12\n"))
        self.assertEqual(self.b.read_bytes(), candidate)

    def test_missing_last_column(self):
        bad = (SAMPLES / "bad.txt").read_bytes().replace(b"\r\n", b"\n")
        self.assertEqual(bad, self.valid[:-2] + b"\n")
        self.check_rejected(bad, 7)

    def test_line_number_counts_blank_lines(self):
        # 第 6 行的归还日期改为无效日期，前面保留两行空行。
        data = self.valid.replace(b"[LOANS]", b"\n\n[LOANS]")
        data = data.replace(b"2024-02-29\n", b"2024-02-30\n")
        self.check_rejected(b"\xef\xbb\xbf" + data.replace(b"\n", b"\r\n"), 8)

    def test_second_open_loan_at_eof(self):
        self.check_rejected(self.valid + b"K01|U03|2024-03-04|2024-03-05|", 8)

    def test_empty_sections_replace_both_lists(self):
        empty = (SAMPLES / "empty.txt").read_bytes().replace(b"\r\n", b"\n")
        self.b.write_bytes(empty)
        out = self.menu("1\nB.txt\n8\nK01\n12\n")
        self.assertIn("加载成功：器材 0 件，借用记录 0 条", out)
        self.assertIn("器材不存在", out)
        self.assertIn("保存成功：B.txt", out)
        self.assertEqual(self.b.read_bytes(), empty)
        self.assertEqual(self.a.read_bytes(), self.valid)


if __name__ == "__main__":
    exe = Path(sys.argv.pop(1)).resolve()
    unittest.main()
