"""保存、重启与临时文件冲突的菜单测试。Codex 辅助编写。
运行 python tests/test_storage_save.py build/equipment_loan.exe -v
所有写操作只使用临时目录内的副本。
"""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


SAMPLES = Path(__file__).resolve().parents[1] / "data/storage"
RETURN = "7\nK01\n2024-03-03\n"


class SaveTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.ledger = self.root / "A.txt"
        self.staging = self.root / "A.txt.tmp"
        self.valid = (SAMPLES / "valid.txt").read_bytes().replace(b"\r\n", b"\n")
        self.assertTrue(self.valid.endswith(b"|\n"))
        self.ledger.write_bytes(self.valid)

    def menu(self, commands):
        # 每次调用都启动新进程，确保重启后的查询来自磁盘。
        run = subprocess.run([exe, self.ledger.name], cwd=self.root, check=True, timeout=10,
                             input=(commands + "0\n").encode(), stdout=subprocess.PIPE)
        return run.stdout.decode("utf-8")

    def test_return_persists_in_order(self):
        out = self.menu(RETURN + "12\n")
        self.assertIn("归还成功", out)
        self.assertIn("保存成功：A.txt", out)
        expected = self.valid[:-1] + b"2024-03-03\n"
        self.assertEqual(self.ledger.read_bytes(), expected)
        self.assertFalse(self.staging.exists())

        out = self.menu("8\nK01\n12\n")
        rows = [s.split() for s in out.splitlines() if s.startswith(("U01 ", "U02 "))]
        self.assertEqual(rows, [
            ["U01", "2024-02-28", "2024-02-29", "2024-02-29"],
            ["U02", "2024-03-01", "2024-03-02", "2024-03-03"],
        ])
        self.assertIn("保存成功：A.txt", out)
        self.assertEqual(self.ledger.read_bytes(), expected)

    def test_normalize_without_losing_empty_return_field(self):
        # 输入同时有 BOM、CRLF，末行以竖线结束，没有换行符。
        data = b"\xef\xbb\xbf" + self.valid[:-1].replace(b"\n", b"\r\n")
        self.ledger.write_bytes(data)
        self.assertIn("保存成功：A.txt", self.menu("12\n"))
        self.assertEqual(self.ledger.read_bytes(), self.valid)
        self.assertIn("未归还", self.menu("8\nK01\n"))

    def test_existing_tmp_directory_survives(self):
        self.staging.mkdir()
        marker = self.staging / "keep.txt"
        marker.write_bytes(b"keep")
        self.assertIn("保存成功", self.menu(RETURN + "12\n"))
        self.assertEqual(marker.read_bytes(), b"keep")
        self.assertIn("2024-03-03", self.menu("8\nK01\n"))

    def test_existing_tmp_file_should_survive(self):
        self.staging.write_bytes(b"keep")
        self.assertIn("保存成功", self.menu(RETURN + "12\n"))
        self.assertEqual(self.staging.read_bytes(), b"keep")
        self.assertEqual(self.ledger.read_bytes(), self.valid[:-1] + b"2024-03-03\n")

    def test_occupied_slots_are_skipped(self):
        occupied = self.root / ".equipment-stage-0"
        occupied.mkdir()
        (occupied / "ledger.tmp").write_bytes(b"keep")
        other = self.root / ".equipment-stage-1"
        other.write_bytes(b"keep")
        before = set(self.root.iterdir())
        self.assertIn("保存成功", self.menu(RETURN + "12\n"))
        self.assertEqual((occupied / "ledger.tmp").read_bytes(), b"keep")
        self.assertEqual(other.read_bytes(), b"keep")
        self.assertEqual(set(self.root.iterdir()), before)

    def test_no_free_slot_preserves_disk_and_memory(self):
        for i in range(64):
            (self.root / f".equipment-stage-{i}").mkdir()
        out = self.menu(RETURN + "12\n8\nK01\n")
        self.assertIn("保存失败", out)
        self.assertRegex(out, r"U02\s+2024-03-01\s+2024-03-02\s+2024-03-03")
        self.assertEqual(self.ledger.read_bytes(), self.valid)
        self.assertIn("未归还", self.menu("8\nK01\n"))
        self.assertEqual(len(list(self.root.glob(".equipment-stage-*"))), 64)


if __name__ == "__main__":
    exe = Path(sys.argv.pop(1)).resolve()
    unittest.main()
