# M1 模块设计：借用记录、借出、归还与历史查询

本文对应 @ElementaryEunectes 的 M1 分工，记录社团器材借还系统中借还模块的设计。公共数据结构和函数声明以 [C++17 公共头文件](../../../include/equipment/project_api.hpp) 为准，数据字段和模块接口见 [M1 数据字段、文件格式与 C++ 接口](../data-and-api.md)，总体范围和界面方案见 [总体设计与集成方案](xiaoxiongxiong.md)。

## 1. 职责与边界

| 本模块负责 | 说明 |
| --- | --- |
| 借用记录单链表 | 维护 `ProjectData::loanHead` 指向的借用记录链表，新记录尾插，不删除结点。 |
| 借出 | 校验编号、借用人代号和日期，检查器材存在且没有未归还记录，追加一条 `returnedOn` 为空的记录。 |
| 归还 | 找到该器材 `returnedOn` 为空的记录并填写归还日期；找不到时返回 `NotBorrowed`。 |
| 历史查询 | 按借用链表顺序返回指定器材的全部记录；器材存在但没有记录时返回空结果。 |
| 状态约定 | 不存储状态，由“是否存在 `returnedOn` 为空的记录”判断借出中，同一器材最多一条。 |
| 测试设计 | 覆盖重复借出、重复归还、从未借出、日期先后、编号与代号边界、历史顺序和输出向量语义。 |

本模块**不负责**器材台账（`src/inventory.cpp`）、文件加载与保存（`src/storage.cpp`）、查询、排序、统计和逾期筛选（`src/reports.cpp`），以及菜单和界面集成（`src/main.cpp`）。`isValidDate`、`clear` 属于公共操作，放在 `src/common.cpp`；公共校验和查找在 `src/internal.hpp`。

## 2. 问题分析

- 一次借用从借出到归还包含器材编号、借用人代号、借出日期、应还日期和归还日期，先用 `Loan` 结构体表示一条记录，再由结点保存到单链表。新记录只从尾部追加，历史顺序就是发生顺序，查询时不需要再排序。
- 归还不摘除结点，只填写 `returnedOn`。这样同一器材的历次借用都留在链表中，删除器材时也能据此判断 `HasLoanHistory`。
- 文档约定状态从当前未归还记录推导：`returnedOn` 为空且 `dueOn` 早于查询日期才是已逾期，到期当天仍是借出中。因此借还模块只维护 `returnedOn` 是否为空，不引入状态字段。
- 同一器材任意时刻最多一条未归还记录。借出前要查有没有这样的记录，归还时也要靠它定位要写日期的结点，这是借出查重和归还的共同依据。
- 器材和记录通过 `equipmentId` 字符串关联，不保存器材结点指针。器材删除受 `HasLoanHistory` 限制，但记录本身不依赖器材结点的地址，不会出现悬挂指针。
- 所有写操作先完成参数校验和查找，再修改链表；失败时链表保持原样。历史查询的 `rows` 在参数校验失败时也不清空。

## 3. 数据结构

借用记录由 `Loan` 表示：

| 字段 | 类型 | 约定 |
| --- | --- | --- |
| `equipmentId` | `std::string` | 对应已存在的器材编号；编号规则同 `Equipment::id` |
| `borrowerCode` | `std::string` | 借用人代号，必填，不含竖线、Tab、换行等控制字符，不带首尾空格 |
| `borrowedOn` | `std::string` | 借出日期，有效的 `YYYY-MM-DD` |
| `dueOn` | `std::string` | 应还日期，有效的 `YYYY-MM-DD`，不早于 `borrowedOn` |
| `returnedOn` | `std::string` | 实际归还日期，未归还时为空；填写时不早于 `borrowedOn` |

结点与数据持有者：

```cpp
struct LoanNode {
    Loan value;
    LoanNode* next = nullptr;
};

struct ProjectData {
    EquipmentNode* equipmentHead = nullptr;
    LoanNode* loanHead = nullptr;
};
```

记录链表的三个不变量：

1. 同一器材最多一条 `returnedOn` 为空的记录；
2. 存在这样的记录当且仅当器材处于借出中；
3. 归还后记录保留，`returnedOn` 一旦写入，重复归还不能改写它。

## 4. 函数行为

### 4.1 `borrowEquipment`

校验顺序：编号格式 → 借用人代号 → 借出日期与应还日期格式 → 应还日期不早于借出日期 → 器材存在 → 没有未归还记录。全部通过后新建 `LoanNode` 尾插，`returnedOn` 留空。任一步失败直接返回，不修改链表。

- 编号格式不合法返回 `InvalidField`；格式合法但查不到器材返回 `EquipmentNotFound`。
- 日期格式、月天数或先后关系不对返回 `InvalidDate`。
- 器材已有未归还记录返回 `AlreadyBorrowed`，不覆盖原借用人。

### 4.2 `returnEquipment`

校验编号格式与归还日期格式后查找器材：器材不存在返回 `EquipmentNotFound`；该器材没有 `returnedOn` 为空的记录返回 `NotBorrowed`，重复归还和从未借出都落在这里；归还日期早于这条记录的 `borrowedOn` 返回 `InvalidDate`；通过后只把 `returnedOn` 写入这条记录。借用人、借出日期和应还日期保持不变，其他记录不受影响。

不能简单地“取该器材最后一条记录并写入归还日期”：第一次归还后该记录已有 `returnedOn`，第二次调用仍会命中同一条并覆盖原归还日期。按 `returnedOn` 为空查找，才能保证重复归还既被拒绝、也不改写历史。

### 4.3 `getLoanHistory`

先校验编号格式，再确认器材存在；前两步失败时不改动 `rows`（保留调用方原有内容）。校验通过后先清空 `rows`，再遍历 `loanHead`，把 `equipmentId` 相同的记录按链表顺序复制进去。器材存在但没有借用记录时返回 `None` 和空向量；返回的向量中保存的是记录副本，修改它不影响链表。

## 5. 错误码汇总

| 情形 | `Error` |
| --- | --- |
| 编号格式非法、借用人代号为空/含竖线或控制字符/带首尾空格 | `InvalidField` |
| 日期格式或月天数非法、应还早于借出、归还早于借出 | `InvalidDate` |
| 编号合法但器材不存在（借出、归还、历史） | `EquipmentNotFound` |
| 器材已有未归还记录 | `AlreadyBorrowed` |
| 没有未归还记录（重复归还、从未借出） | `NotBorrowed` |

以上错误的 `line` 均为 0。接口的 `Error` 枚举没有单独的“重复归还”，界面需要区分时先用 `getLoanHistory` 看有没有记录。

## 6. 边界处理

- 日期用 `YYYY-MM-DD` 定长补零格式，合法日期可直接按字符串比较；`isValidDate` 已先保证格式，所以“应还不早于借出”的比较成立，不会出现 `2026-2-3` 这类未补零输入。
- 闰年按能被 4 整除且不能被 100 整除，或能被 400 整除判断；年份范围 0001–9999。`2024-02-29`、`2000-02-29` 有效，`2023-02-29`、`1900-02-29`、`0000-01-01` 无效。
- 应还日期等于借出日期允许借出；归还日期等于借出日期允许归还；到期当天由 reports 判定为借出中，不算逾期。
- 编号 1–16 位，首字符为大写字母或数字，其余为大写字母、数字或连字符；编号匹配不做大小写转换，`a01` 不是合法编号。
- 借用人代号内部可以有空格，首尾空格和 Tab 应由调用方去掉后再传入，否则返回 `InvalidField`。

## 7. 与其它模块的接口

- **器材删除（inventory）**：`removeEquipment` 删除前检查借用链表中是否存在该器材的任何记录，有则返回 `HasLoanHistory`；本模块不删除记录。
- **文件加载（storage）**：按文件中的顺序尾插 `LoanNode`，并保证同一器材最多一条未归还记录；本模块假定加载后的数据满足这一约束。
- **文件保存（storage）**：按 `loanHead` 顺序输出 `equipmentId|borrowerCode|borrowedOn|dueOn|returnedOn`，未归还行的末尾保留 `|`。
- **逾期与统计（reports）**：只读 `returnedOn`、`dueOn` 和查询日期，不修改记录；逾期条件为 `returnedOn` 为空且 `dueOn < asOf`。

## 8. 测试映射

测试代码为 [tests/test_loans.cpp](../../../tests/test_loans.cpp)，用例表为 [tests/cases-loans.md](../../../tests/cases-loans.md)，10 组用例共 104 项断言。

| 用例编号 | 覆盖点 | 对应函数 |
| --- | --- | --- |
| L-01 ~ L-04 | 日期合法范围、闰年、月日、格式 | `isValidDate` |
| L-05 | 清空两条链表、重复调用安全 | `clear` |
| L-06 ~ L-08、L-13 ~ L-15 | 借出成功、同日借还、尾插顺序、不存在、重复借出、校验顺序 | `borrowEquipment` |
| L-09 ~ L-12 | 编号、借用人代号、日期格式、日期先后 | `borrowEquipment` |
| L-16 ~ L-21 | 归还成功、重复归还、从未借出、非法入参、归还早于借出、同日归还 | `returnEquipment` |
| L-22 ~ L-25 | 归还后再借、历史过滤与顺序、失败保留输出、无历史返回空 | `getLoanHistory` |
| L-26 | 编号长度与字符边界、历史返回副本 | `borrowEquipment`、`getLoanHistory` |
| L-27 | 多器材交替借还、重复归还不改写原归还日期、历史顺序 | `borrowEquipment`、`returnEquipment`、`getLoanHistory` |
| L-28 | 历史借期重叠（P2-03 口径：不按区间重叠拒绝） | `borrowEquipment`、`returnEquipment`、`getLoanHistory` |
