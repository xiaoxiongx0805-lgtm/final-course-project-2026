"""控制台菜单、输入校验与跨模块流程的回归测试。

运行：python tests/test_console_menu.py build/equipment_loan.exe -v
所有写操作只使用临时目录中的样例副本。
"""
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest


SAMPLE = Path(__file__).resolve().parents[1] / "data" / "sample-v1.txt"


class ConsoleMenuTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.ledger = self.root / "ledger.txt"
        self.ledger.write_bytes(SAMPLE.read_bytes())

    def menu(self, commands, *args):
        run = subprocess.run([exe, *(args or (self.ledger.name,))], cwd=self.root, check=True,
                             timeout=10, input=commands.encode("utf-8"), stdout=subprocess.PIPE)
        return run.stdout.decode("utf-8").replace("\r\n", "\n")

    def test_blank_and_invalid_menu_choices(self):
        out = self.menu("\nabc\n1234\n99\n  0  \n")
        self.assertEqual(out.count("无效选项，请重新选择"), 4)
        self.assertNotIn("器材编号（如 A05）", out)
        # 筛选编号直接回车表示“全部”；关键字回车表示不过滤。
        out = self.menu("2\n\n\n0\n")
        self.assertIn("共 4 件（查询日期 ", out)
        self.assertIn("筛选序号无效", self.menu("2\n9\n0\n"))

    def test_filter_zero_is_not_all(self):
        self.assertIn("筛选序号无效", self.menu("2\n0\n0\n"))

    def test_cancel_exit_and_reload_then_save(self):
        out = self.menu("3\nZ99\nLamp\nPhoto\n0\n\n1\n\nn\n12\n0\n")
        self.assertEqual(out.count("有未保存的修改"), 2)
        self.assertIn("已取消加载", out)
        self.assertIn(b"Z99|Lamp|Photo", self.ledger.read_bytes())

    def test_confirm_switch_and_exit(self):
        other = self.root / "b.txt"
        other.write_bytes(SAMPLE.read_bytes())
        out = self.menu("3\nZ99\nLamp\nPhoto\n1\nb.txt\nY\n2\n1\nZ99\n9\n1\n2\n0\nY\n12\n")
        self.assertEqual(out.count("有未保存的修改"), 2)
        self.assertIn("未找到匹配器材", out)
        self.assertNotIn("保存成功", out)
        for path in (other, self.ledger):
            self.assertEqual(path.read_bytes(), SAMPLE.read_bytes())

    def test_failed_save_keeps_warning(self):
        # 占用全部候选目录，稳定模拟无法创建暂存位置。
        for i in range(64):
            (self.root / f".equipment-stage-{i}").mkdir()
        out = self.menu("7\nA02\n2026-12-07\n12\n0\nY\n")
        self.assertIn("保存失败", out)
        self.assertIn("有未保存的修改", out)
        self.assertEqual(self.ledger.read_bytes(), SAMPLE.read_bytes())

    def test_unicode_paths(self):
        a = self.root / "台账 甲.txt"
        b = self.root / "台账 乙.txt"
        a.write_bytes(SAMPLE.read_bytes())
        b.write_bytes(SAMPLE.read_bytes())
        out = self.menu("3\nZ99\n灯\n摄影\n12\n1\n台账 乙.txt\n3\nZ98\n灯\n摄影\n12\n0\n", a.name)
        self.assertEqual(out.count("保存成功"), 2)
        self.assertIn(b"Z99|", a.read_bytes())
        self.assertNotIn(b"Z99|", b.read_bytes())
        self.assertIn(b"Z98|", b.read_bytes())

    def test_no_edit_before_load(self):
        self.assertIn("请先用菜单 1 加载", self.menu("3\n0\n", "missing.txt"))

    def test_query_date_validation_and_filter(self):
        out = self.menu("11\n2026-02-30\n11\n2026-12-06\n10\n2\n3\nA03\n2\n4\nA02\n0\n")
        self.assertRegex(out, r"日期不合法，仍使用 \d{4}-\d{2}-\d{2}")
        self.assertIn("查询日期已设置为 2026-12-06", out)
        self.assertRegex(out, r"投影\s+1\s+0\s+0\s+1")
        self.assertRegex(out, r"摄影\s+1\s+1\s+0\s+2")
        self.assertRegex(out, r"音频\s+0\s+0\s+1\s+1")
        self.assertRegex(out, r"共 1 件（查询日期 2026-12-06）")
        self.assertRegex(out, r"A03\s+相机三脚架\s+摄影\s+借出中\s+2026-12-10")
        self.assertRegex(out, r"A02\s+无线麦克风\s+音频\s+已逾期\s+2026-12-05")
        self.assertIn("未找到匹配器材", self.menu("2\n1\n不存在\n0\n"))

    def test_inventory_add_edit_delete_validation(self):
        commands = ("3\n Z99 \n Tripod \n Photo \n"
                    "3\nZ99\nOther\nPhoto\n"
                    "3\nbad\nName\nCat\n"
                    "4\nZ99\nTripod Pro\nPhoto\n"
                    "2\n1\nZ99\n"
                    "5\nA02\n"
                    "5\nZ99\n"
                    "2\n1\nZ99\n"
                    "0\n")
        out = self.menu(commands)
        self.assertIn("新增成功", out)
        self.assertIn("编号已存在", out)
        self.assertIn("输入不合法", out)
        self.assertIn("修改成功", out)
        self.assertRegex(out, r"Z99\s+Tripod Pro\s+Photo\s+在库\s+-")
        self.assertIn("该器材有借用记录，不能删除", out)
        self.assertIn("删除成功", out)
        self.assertIn("未找到匹配器材", out)

    def test_borrow_return_history_sort_statistics_and_reload(self):
        commands = ("11\n2026-12-06\n"
                    "6\nA01\nU01\n2026-12-01\n2026-12-06\n"
                    "6\nA01\nU02\n2026-12-06\n2026-12-08\n"
                    "2\n3\nA01\n"
                    "11\n2026-12-07\n2\n4\nA01\n"
                    "7\nA01\n2026-12-07\n"
                    "7\nA01\n2026-12-08\n"
                    "8\nA01\n"
                    "9\n0\n1\n"
                    "9\n2\n2\n"
                    "2\n1\n\n"
                    "10\n"
                    "12\n0\n")
        out = self.menu(commands)
        self.assertIn("借出成功", out)
        self.assertIn("该器材已借出，不能重复借出", out)
        self.assertRegex(out, r"A01\s+便携投影仪\s+投影\s+借出中\s+2026-12-06")
        self.assertRegex(out, r"A01\s+便携投影仪\s+投影\s+已逾期\s+2026-12-06")
        self.assertIn("归还成功", out)
        self.assertIn("该器材当前没有未归还记录", out)
        self.assertRegex(out, r"U01\s+2026-12-01\s+2026-12-06\s+2026-12-07")
        self.assertIn("排序参数无效", out)
        self.assertIn("排序完成", out)
        self.assertIn("保存成功", out)
        tail = out.rsplit("排序完成", 1)[1]
        order = [line.split()[0] for line in tail.splitlines() if re.match(r"^A\d+\s", line)]
        self.assertEqual(order, ["A04", "A03", "A02", "A01"])
        self.assertRegex(tail, r"投影\s+1\s+0\s+0\s+1")
        self.assertRegex(tail, r"摄影\s+1\s+1\s+0\s+2")
        self.assertRegex(tail, r"音频\s+0\s+0\s+1\s+1")
        self.assertRegex(tail, r"合计\s+2\s+1\s+1\s+4")
        disk = self.ledger.read_bytes()
        self.assertIn(b"A01|U01|2026-12-01|2026-12-06|2026-12-07\n", disk)
        self.assertNotIn(b"|2026-12-08\n", disk)
        self.assertTrue(disk.endswith(b"\n"))
        # 保存后的链表已按名称降序重排；重启只读文件也能查到历史与状态。
        reloaded = self.menu("8\nA01\n0\n")
        self.assertRegex(reloaded, r"U01\s+2026-12-01\s+2026-12-06\s+2026-12-07")
        reopened = self.menu("11\n2026-12-07\n2\n4\n\n0\n")
        self.assertRegex(reopened, r"A02\s+无线麦克风\s+音频\s+已逾期\s+2026-12-05")
        self.assertNotRegex(reopened, r"^A01\s", reopened)


if __name__ == "__main__":
    exe = Path(sys.argv.pop(1)).resolve()
    unittest.main()
