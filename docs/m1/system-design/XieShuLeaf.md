# M1 模块设计：器材台账（单链表、编号查重、增删改查）

本文对应 @XieShuLeaf 的 M1 分工，记录社团器材借还系统中器材台账模块的设计思路。公共数据结构和函数声明以 [C++17 公共头文件](../../../include/equipment/project_api.hpp) 为准，数据字段和模块接口见 [M1 数据字段、文件格式与 C++ 接口](../data-and-api.md)，总体范围和界面方案见 [总体设计与集成方案](xiaoxiongxiong.md)。

## 1. 职责与边界

| 本模块负责 | 说明 |
| --- | --- |
| 器材单链表 | 维护 `ProjectData::equipmentHead` 指向的器材结点链表，按插入顺序保存台账。 |
| 编号查重 | 新增器材前按编号顺序查找，保证编号唯一。 |
| 器材新增 | 校验编号、名称、类别后追加到链表尾部。 |
| 器材修改 | 按编号定位器材，只修改名称和类别，编号建立后不变。 |
| 器材删除 | 按编号找到目标结点，摘链并释放；存在任何借用历史时拒绝删除。 |
| 字段校验 | 校验编号格式、文本字段和控制字符规则，失败时保持链表不变。 |
| 测试设计 | 覆盖空链表、重复编号、删除首尾结点、编号边界和借用历史限制。 |

本模块**不负责**查询、排序、分类统计（由 `src/reports.cpp` 实现），借出、归还和历史查询（由 `src/loans.cpp` 实现），文件加载与保存（由 `src/storage.cpp` 实现），以及菜单和界面集成。`clear` 和日期校验属于公共操作，统一放在 `src/common.cpp`。

## 2. 问题分析

- 每件器材有多个不同类型的数据项，适合先定义 `Equipment` 结构体，再由结点数据域保存一条完整记录。
- 台账需要频繁新增、删除，且删除时并不要求按下标随机访问；使用单链表可以避免数组删除时的元素搬移，结点插入和摘除只改变指针。
- 编号是器材的唯一标识，用于修改、删除、借出、归还和历史查询之间的关联。新增前必须查重，否则同一编号可能对应多个结点。
- 器材可以有多条历史借用记录，但同一时刻最多有一条未归还记录。只要编号出现在借用记录中，删除器材就会破坏历史引用，因此删除前必须检查借用记录链表。
- 所有失败操作应先完成参数校验和查找，再修改链表；避免字段非法、目标不存在或还有借用历史时留下不完整的链表。

## 3. 数据格式与字段

器材记录由 `Equipment` 表示：

| 字段 | 类型 | 约定 |
| --- | --- | --- |
| `id` | `std::string` | 唯一编号；1～16 位，首字符为大写字母或数字，其余字符为大写字母、数字或连字符 |
| `name` | `std::string` | 器材名称，非空；不能包含竖线、Tab、换行、回车或其他控制字符 |
| `category` | `std::string` | 器材类别，非空；字符约束与名称相同 |

调用方传入前需要去掉字段首尾的空格和 Tab。字段内不得含竖线，是因为数据文件用 `|` 分隔字段：

```text
EQUIPMENT_LOAN_V1
[EQUIPMENT]
A01|便携投影仪|投影
A02|无线麦克风|音频
A03|相机三脚架|摄影
```

`[EQUIPMENT]` 区段每行固定为 `id|name|category` 三列；借用记录保存在 `[LOANS]` 区段，具体字段、文件格式和错误行号规则见 [数据字段、文件格式与 C++ 接口](../data-and-api.md)。文件读写由 `loadData`、`saveData` 两个函数完成，本模块只负责内存中的器材链表和字段规则，文件格式必须与这里的字段约束保持一致。

## 4. 核心数据结构

### 4.1 结点与项目数据

```cpp
struct EquipmentNode {
    Equipment value;        // 数据域：一条器材记录
    EquipmentNode* next;    // 指针域：指向直接后继
};

struct ProjectData {
    EquipmentNode* equipmentHead = nullptr;  // 器材单链表表头
    LoanNode* loanHead = nullptr;            // 借用记录单链表表头
};
```

器材链表示意：

```text
equipmentHead
    |
    v
+----------------------+     +----------------------+     +------+
| A01 投影仪  投影     |     | A02 麦克风  音频     |     | ...  |
| next --------------------->| next --------------------->| null |
+----------------------+     +----------------------+     +------+
```

- 链表顺序就是 `addEquipment` 的插入顺序；新增总是追加到尾部。
- 结点由 `new` 单独申请，删除某个结点时用 `delete` 释放；程序退出或重新加载前由公共函数 `clear` 释放两条链表的全部结点。
- 器材状态不保存在 `Equipment` 中。界面和统计模块根据“该编号当前未归还的借用记录 + 查询日期”推导在库、借出中或已逾期；器材台账模块只在删除时读取借用记录判断是否有历史。
- 采用手写单链表保存核心数据，不把 `std::list` 等 STL 容器作为台账的底层存储；展示时使用的 `std::vector` 只保存查询结果副本。

### 4.2 状态与借用历史的约定

| 条件 | 状态 |
| --- | --- |
| 该器材没有 `returnedOn` 为空的借用记录 | 在库 |
| 有未归还记录，且 `dueOn >= asOf` | 借出中 |
| 有未归还记录，且 `dueOn < asOf` | 已逾期 |

到期当天 `dueOn == asOf` 仍算借出中。删除器材时检查的是**任意一条**借用记录，已经归还的历史记录也会阻止删除；这保证了按编号查询历史时不会出现悬空引用。

## 5. 功能模块图

```mermaid
flowchart LR
    UI["控制台菜单 / 后续 Qt 界面"] --> Inv["器材台账模块"]
    Inv --> Add["addEquipment<br/>新增器材"]
    Inv --> Upd["updateEquipment<br/>修改名称与类别"]
    Inv --> Del["removeEquipment<br/>删除器材"]

    Add --> Val["detail::isValidEquipmentId<br/>detail::isValidTextField"]
    Upd --> Val
    Del --> IdCheck["detail::isValidEquipmentId"]

    Add --> Dup["按编号顺序查重"]
    Add --> Tail["追加到 equipmentHead 尾部"]
    Upd --> Find["按编号查找结点"]
    Find --> Change["更新 name / category"]
    Del --> Prev["顺序查找并记录前驱"]
    Del --> History["检查借用记录链表"]
    Prev --> Unlink["摘链并释放结点"]
    History --> Unlink

    Clear["clear（公共函数）"] --> Nodes["释放 equipmentHead 与 loanHead"]
```

## 6. 函数设计与接口说明

| 函数 | 主要输入 | 输出 | 设计行为 |
| --- | --- | --- | --- |
| `addEquipment` | `ProjectData&`、`Equipment` | `Result` | 先校验编号、名称、类别，再查重；通过后申请结点并尾插 |
| `updateEquipment` | `ProjectData&`、编号、新名称、新类别 | `Result` | 校验字段，按编号查找后更新非编号字段 |
| `removeEquipment` | `ProjectData&`、编号 | `Result` | 校验编号，查找目标并记录前驱；有借用历史则拒绝，否则摘链并 `delete` |
| `clear` | `ProjectData&` | 无 | 公共函数，遍历释放器材链表和借用链表，头指针置空 |

模块内部辅助函数主要放在 `src/internal.hpp`：

| 辅助函数 | 用途 |
| --- | --- |
| `detail::isValidEquipmentId` | 检查编号长度、首字符和允许字符 |
| `detail::isValidTextField` | 检查名称、类别非空且不含禁用字符 |
| `detail::findEquipment` | 按编号顺序遍历并返回结点指针 |
| `detail::hasAnyLoan` | 判断某编号是否出现过任意借用记录 |

错误码含义：

| 返回码 | 触发条件 |
| --- | --- |
| `Error::None` | 操作成功，`line` 为 0 |
| `Error::InvalidField` | 编号或文本字段格式不合法 |
| `Error::DuplicateId` | 新增时编号已经存在 |
| `Error::EquipmentNotFound` | 修改或删除的编号不存在 |
| `Error::HasLoanHistory` | 要删除的器材已经有借用记录（含已归还记录） |

## 7. 关键算法与流程

### 7.1 新增器材

1. 校验 `id` 的格式，以及 `name`、`category` 非空且没有竖线、控制字符；
2. 从头结点开始逐个比较编号，若已存在则返回 `DuplicateId`；
3. 若链表为空，新结点成为 `equipmentHead`；
4. 否则从表头遍历到尾结点，把新结点接到尾结点的 `next`。

新增到表尾可以保持记录顺序与操作顺序一致。由于 `ProjectData` 只有头指针，尾插需要遍历到表尾，时间复杂度为 O(n)。

### 7.2 修改器材

1. 校验编号、新名称和新类别；
2. 从 `equipmentHead` 开始查找目标结点；
3. 找不到返回 `EquipmentNotFound`；
4. 只把目标的 `name`、`category` 改成新值，`id` 保持不变。

字段非法、目标不存在或失败时不修改任何已有结点。

### 7.3 删除器材与指针变化

1. 校验编号格式；
2. 用 `prev`、`cur` 两个指针查找目标结点；`prev` 保存前驱；
3. 找不到时返回 `EquipmentNotFound`；
4. 若 `hasAnyLoan` 找到该编号的借用记录，返回 `HasLoanHistory`；
5. 摘链时区分两种情况：
   - 删除表头：`equipmentHead = cur->next`；
   - 删除中间或表尾：`prev->next = cur->next`；
6. 最后 `delete cur`，释放结点内存。

```cpp
if (prev == nullptr) {
    data.equipmentHead = cur->next;
} else {
    prev->next = cur->next;
}
delete cur;
```

查找、查重和历史检查都需要顺序遍历，单向链表不支持反向遍历；本模块不保存尾指针，操作最坏时间复杂度为 O(n)。

## 8. 边界条件与错误处理

| 情况 | 预期行为 |
| --- | --- |
| 空链表修改、删除 | 返回 `EquipmentNotFound` |
| 空链表新增第一件器材 | 新结点成为表头 |
| 删除唯一结点 | 头指针变为 `nullptr` |
| 删除表头 | 直接更新 `equipmentHead` |
| 删除中间或表尾结点 | 前驱跳过目标，目标被释放 |
| 重复编号 | 返回 `DuplicateId`，不新增结点 |
| 编号长度为 16 | 接受 |
| 编号长度为 17、编号含小写字母、以连字符开头 | 返回 `InvalidField` |
| 编号以数字开头、内部含连字符 | 接受 |
| 名称为空、类别为空 | 返回 `InvalidField` |
| 字段含竖线、Tab 或首尾空格 | 返回 `InvalidField` |
| 有未归还借用记录 | 删除返回 `HasLoanHistory` |
| 有已归还历史记录 | 删除仍返回 `HasLoanHistory` |
| 失败的新增、修改或删除 | 原链表内容保持不变 |

## 9. 测试设计

测试代码位于 [tests/test_inventory.cpp](../../../tests/test_inventory.cpp)，详细用例表见 [tests/cases-inventory.md](../../../tests/cases-inventory.md)：

- 6 组用例、42 项断言，覆盖新增、查重、修改、删除、空链表、唯一结点、编号边界和借用历史限制；
- 分工要求的必测点对应如下：

| 分工测试要求 | 对应测试 |
| --- | --- |
| 空链表 | 空链表修改、删除返回 `EquipmentNotFound`；空链表新增第一件器材；删除唯一结点后链表为空 |
| 重复编号 | 已存在 A01 时再次新增 A01 返回 `DuplicateId`，链表长度不变 |
| 删除首尾节点 | 删除表头后头指针前移；删除表尾后尾结点 `next` 为空；另外覆盖删除中间结点 |
| 已归还历史 | 有归还日期的历史记录同样使删除返回 `HasLoanHistory` |

在 Windows MSVC 构建中运行 `test_inventory`，当前结果为：`通过 42 项，失败 0 项`。

## 10. 与其他模块的衔接

- **查询与统计**：`queryEquipment`、`sortEquipment`、`countByCategory` 由 `reports.cpp` 使用同一套 `equipmentHead`，本模块不重复实现排序和统计。
- **借还模块**：`borrowEquipment`、`returnEquipment`、`getLoanHistory` 通过编号与器材关联；删除器材前读取 `loanHead` 判断是否会破坏历史。
- **数据文件**：`loadData` 读取 `[EQUIPMENT]` 时按本模块的编号和文本规则校验，`saveData` 写入 `id|name|category` 行；格式不一致时由加载函数返回文件格式错误。
- **公共操作**：`clear` 统一释放两条链表，`isValidDate` 用于日期校验；本模块本身不处理日期。
- **界面**：菜单和后续 Qt 界面只通过公共接口调用 `addEquipment`、`updateEquipment`、`removeEquipment`，成功后按需要重新查询列表。

更细的实现说明见 [M2 器材台账数据结构与接口说明](../../m2/equipment-ledger.md)。

## 11. 设计取舍

- **单链表而不是数组**：器材增删只改指针，不需要搬移其他记录；代价是不能按序号随机访问，查找需要 O(n) 遍历。
- **头插还是尾插**：选择尾插，使台账顺序与输入顺序一致；代价是每次新增都要遍历到表尾。
- **编号不修改**：修改操作只更新名称和类别，避免借用记录和界面引用因编号变化而失配。
- **有历史就不能删除**：保留完整历史查询能力，删除操作宁可拒绝也不留下悬空的借用记录。
- **字段校验前置**：所有写操作先校验再落地，失败时链表不变，界面只需根据返回的错误码提示原因。
