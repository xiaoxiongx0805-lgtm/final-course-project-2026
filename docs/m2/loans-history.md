# 借用记录模块数据结构与接口说明

本文对应控制台版与桌面版共用的借还模块，实现位置为 [src/loans.cpp](../../src/loans.cpp)，公共函数声明以 [project_api.hpp](../../include/equipment/project_api.hpp) 为准；字段校验与查找在 [src/internal.hpp](../../src/internal.hpp)，模块设计见 [M1 借还设计稿](../m1/system-design/ElementaryEunectes.md)。本文说明数据结构、函数行为、边界与复杂度、测试覆盖，并给出 P2-03 借期重叠的口径。

## 1. 数据对象

一条借用记录由 `Loan` 结构体表示：

| 字段 | 类型 | 含义与约束 |
| --- | --- | --- |
| `equipmentId` | `std::string` | 器材编号，必须是台账中已有的编号；编号规则同器材 |
| `borrowerCode` | `std::string` | 借用人代号，必填；不能含竖线和控制字符，不带首尾空格 |
| `borrowedOn` | `std::string` | 借出日期，`YYYY-MM-DD` |
| `dueOn` | `std::string` | 应还日期，`YYYY-MM-DD`，不早于 `borrowedOn` |
| `returnedOn` | `std::string` | 归还日期，未归还时为空；填写时不早于 `borrowedOn` |

结点采用自行实现的单链表结构，不保存状态字段：

```cpp
struct LoanNode {
    Loan value;        // 数据域：一条借用记录
    LoanNode* next;    // 指针域：指向直接后继
};

struct ProjectData {
    EquipmentNode* equipmentHead = nullptr;
    LoanNode* loanHead = nullptr;
};
```

借用记录只追加、不删除，链表顺序就是借出发生的顺序；历史查询按该顺序返回，不做排序。

## 2. 函数与行为

| 函数 | 主要流程 | 返回结果 |
| --- | --- | --- |
| `borrowEquipment(data, id, borrowerCode, borrowedOn, dueOn)` | 校验编号、借用人代号、两个日期和先后 → 按编号查器材 → 用 `findActiveLoan` 查未归还记录 → 新建结点尾插 | 成功 `None`；字段非法 `InvalidField`；日期不合法或先后颠倒 `InvalidDate`；器材不存在 `EquipmentNotFound`；已有未归还记录 `AlreadyBorrowed` |
| `returnEquipment(data, id, returnedOn)` | 校验编号和日期 → 查器材 → 查 `returnedOn` 为空的记录 → 比对归还日期与借出日期 → 填写 `returnedOn` | 成功 `None`；字段/日期非法 `InvalidField`/`InvalidDate`；器材不存在 `EquipmentNotFound`；没有未归还记录 `NotBorrowed` |
| `getLoanHistory(data, id, rows)` | 校验编号、确认器材存在 → 清空 `rows` → 遍历 `loanHead` 收集同编号记录的副本 | 成功 `None`（无历史时为空向量）；字段非法 `InvalidField`；器材不存在 `EquipmentNotFound` |

实现中的约束：

- **只改当前未归还记录**：`findActiveLoan` 返回第一条 `equipmentId` 相同且 `returnedOn` 为空的结点。重复归还时找不到这条记录，直接返回 `NotBorrowed`，原记录的 `returnedOn` 不会被覆盖。
- **同一器材最多一条未归还记录**：借出前用同一查找判断 `AlreadyBorrowed`，加载文件时由 storage 保证该约束。
- **历史返回副本**：`rows` 里是 `Loan` 的值拷贝，查询后修改它不影响链表。
- **失败不改数据**：校验失败时返回错误码，链表和 `rows` 保持原样（历史查询的 `rows.clear()` 放在校验之后）。

## 3. 状态判定与借用链表的约束

`Loan` 没有状态字段，器材的展示状态由 `returnedOn` 为空的记录和查询日期推导（见 `src/reports.cpp`）：

| 条件 | 状态 |
| --- | --- |
| 没有 `equipmentId` 相同的借用记录，或不存在 `returnedOn` 为空的记录 | 在库 |
| 有 `returnedOn` 为空的记录，`dueOn >= asOf` | 借出中 |
| 有 `returnedOn` 为空的记录，`dueOn < asOf` | 已逾期 |

器材只要有任意借用记录（包括已归还的），`removeEquipment` 就返回 `HasLoanHistory`。

## 4. 借期重叠规则（P2-03 口径）

数据文件格式只要求“同一器材最多一条未归还记录”，`docs/m1/data-and-api.md` 没有禁止已归还记录的借出日期区间互相重叠。补录历史时可能自然出现这种情况：前一条记录应还日期较晚但已提前归还，随后又再次借出并归还。

因此当前实现与加载校验都**不按借期区间重叠拒绝记录**：

- `borrowEquipment` 只检查是否存在未归还记录，不比较历史记录的 `borrowedOn`/`dueOn`；
- storage 加载时只拒绝“同一器材两条未归还记录”，两条已归还记录的区间重叠仍可加载；
- 若以后需要禁止重叠，应在 storage 加载校验中按器材检查区间并按错误行号拒绝，同时修改 `data-and-api.md` 与本说明。

测试 L-27、L-28 覆盖了“归还后再借、借期落在前一条应还日期之前”的合法路径。

## 5. 边界情况与复杂度

| 情况 | 行为 |
| --- | --- |
| `dueOn == borrowedOn` | 允许借出；`returnedOn == borrowedOn` 允许归还 |
| `returnedOn == dueOn` | 允许归还，不算逾期（逾期由 reports 按 `dueOn < asOf` 判定） |
| 到期当天 | 仍是借出中，不计入逾期 |
| 归还不存在的器材 | `EquipmentNotFound` |
| 归还从未借出或已归还的器材 | `NotBorrowed` |
| 编号格式非法 | 三个函数都返回 `InvalidField` |
| 重复归还 | 返回 `NotBorrowed`，原 `returnedOn` 不变 |
| 历史顺序 | 按 `loanHead` 的遍历顺序，不按日期重排 |

`borrowEquipment` 需要查器材和查未归还记录，各遍历一次链表后再尾插；`returnEquipment` 遍历查找器材与未归还记录；`getLoanHistory` 遍历整条借用链表。设器材数为 m、记录数为 n，三个函数的时间复杂度均为 O(m + n)，额外空间为 O(1)（历史查询的输出向量除外）。

## 6. 测试覆盖

单元测试见 [tests/test_loans.cpp](../../tests/test_loans.cpp)，用例表见 [tests/cases-loans.md](../../tests/cases-loans.md)，10 组用例共 104 项断言：日期合法性与闰年（L-01~L-04）、`clear`（L-05）、借出成功与尾插顺序（L-06~L-08）、借出异常与校验顺序（L-09~L-15）、归还成功与异常（L-16~L-21）、归还后再借与历史（L-22~L-25）、编号边界与副本（L-26）、多器材交替借还与重复归还不改写历史（L-27）、历史借期重叠（L-28）。

集成测试 [tests/test_flow.cpp](../../tests/test_flow.cpp) 在保存重载后核对历史：重复归还返回 `NotBorrowed` 且原归还日期不变；再次借出并归还后历史两条、顺序正确；再次保存重载两条都还在（28 项）。
