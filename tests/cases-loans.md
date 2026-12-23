# 测试用例表 —— 借还模块（@ElementaryEunectes）

被测：`src/loans.cpp`（`borrowEquipment` / `returnEquipment` / `getLoanHistory`）、
`src/common.cpp`（`isValidDate` / `clear`）
测试代码：`tests/test_loans.cpp` —— 7 组用例、**79 项断言**

## 运行方式

```bash
tests/run-tests.sh        # 或在 Windows cmd 里执行 tests\run-tests.bat
# 等价于：
g++ -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Iinclude \
    src/common.cpp src/loans.cpp tests/test_loans.cpp -o tests/test_loans.exe
./tests/test_loans.exe
```

当前结果：编译 0 warning，`通过 79 项，失败 0 项`，退出码 0；完整输出见 `tests/test_loans_run.txt`。

## 用例表

| 编号 | 测试项 | 输入 / 前置 | 预期结果 | 实测 |
|---|---|---|---|---|
| L-01 | 合法日期 | `2026-12-06`、`2024-02-29`、`2000-02-29`、`0001-01-01`、`9999-12-31` | `isValidDate` 全部 true | 通过 |
| L-02 | 平年与整百年闰年判断 | `2023-02-29`、`1900-02-29` | false | 通过 |
| L-03 | 月日范围 | `2026-04-31`、`2026-13-01`、`2026-00-10`、`2026-12-00` | false | 通过 |
| L-04 | 年份与格式 | `0000-01-01`、`2026-1-01`、`2026/12/01`、`"2026-12-01 "`、空串 | false | 通过 |
| L-05 | clear | 2 个器材结点 + 1 条借用记录 | 两头指针置空；对空数据再次调用安全 | 通过 |
| L-06 | 借出成功 | A01 / U01 / 2026-12-01 / 2026-12-05 | `None`，`line==0`；尾插 1 条；字段一致；`returnedOn` 为空；器材结点数不变 | 通过 |
| L-07 | 应还等于借出（同日） | A02 / U02 / 2026-12-03 / 2026-12-03 | `None`，允许借出 | 通过 |
| L-08 | 连续借出尾插顺序 | 先借 A01 再借 A02 | 链表头 A01、尾 A02 | 通过 |
| L-09 | 借出编号非法 | `""`、`a01`、`"A01 "`、17 位编号、`A\|01` | `InvalidField` | 通过 |
| L-10 | 借出借用人代号非法 | `""`、`" U01"`、`"U01 "`、`U\|01`、含 Tab、含换行 | `InvalidField` | 通过 |
| L-11 | 借出日期非法 | 借出 `2026-02-30`；应还 `2026-13-01` | `InvalidDate` | 通过 |
| L-12 | 应还早于借出 | 借出 2026-12-01，应还 2026-11-30 | `InvalidDate`，不新增记录 | 通过 |
| L-13 | 器材不存在 | 编号 `A99`（格式合法） | `EquipmentNotFound` | 通过 |
| L-14 | 重复借出 | A01 已借出给 U01，再借给 U02 | `AlreadyBorrowed`；记录仍 1 条；不覆盖原借用人 | 通过 |
| L-15 | 校验顺序 | 编号非法 + 日期非法 → `InvalidField`；日期非法 + 器材在库 → `InvalidDate` | 先字段后状态 | 通过 |
| L-16 | 归还成功 | A01 归还 2026-12-04 | `None`；填写 `returnedOn`；借用人/借出/应还保留；记录仍在链表 | 通过 |
| L-17 | 重复归还 | 对已归还的 A01 再归还 2026-12-05 | `NotBorrowed`；原归还日期不变 | 通过 |
| L-18 | 归还从未借出的器材 | A02 在库、无记录 | `NotBorrowed` | 通过 |
| L-19 | 归还的非法入参 | 器材 A99；日期 2026-12-32；编号 `a01` | `EquipmentNotFound` / `InvalidDate` / `InvalidField` | 通过 |
| L-20 | 归还早于借出 | 借出 2026-12-03，归还 2026-12-02 | `InvalidDate`；记录保持未归还 | 通过 |
| L-21 | 归还日等于借出日 | 2026-12-03 归还 | `None` | 通过 |
| L-22 | 归还后再次借出 | A01 归还后由 U07 再借 | 2 条记录；历史顺序 U01（已归还）→ U07（未归还） | 通过 |
| L-23 | 历史查询（过滤与顺序） | A01 两条记录在链表中为 U02、U01（日期乱序）；A03 一条 | 只返回本器材记录；按借用链表顺序，不按日期排序；含未归还与已归还 | 通过 |
| L-24 | 历史查询异常保留输出 | 器材 A99 / 编号 `a01` | `EquipmentNotFound` / `InvalidField`；`rows` 原内容不被清空 | 通过 |
| L-25 | 存在但无历史 | A04 无任何借用记录 | `None`，`rows` 被覆盖为空 | 通过 |
| L-26 | 编号边界与历史副本 | 16/17 位编号、连字符开头、数字开头、代号内部空格；修改返回的 `rows` 后再查 | 16 位、数字开头、带连字符可借出；17 位与连字符开头 `InvalidField`；历史为副本 | 通过 |
