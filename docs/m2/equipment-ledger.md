# 器材台账模块数据结构与接口说明

本文对应控制台版 M2 的器材台账模块，实现位置为 [src/inventory.cpp](../../src/inventory.cpp)，公共函数声明以 [project_api.hpp](../../include/equipment/project_api.hpp) 为准；内部字段校验和查找函数集中在 [src/internal.hpp](../../src/internal.hpp)。本文说明模块使用的数据结构、函数行为、边界处理和测试覆盖，供设计报告和验收说明引用。

## 1. 数据对象

器材由 `Equipment` 结构体表示，保存进入链表前的单条记录：

| 字段 | 类型 | 含义与约束 |
| --- | --- | --- |
| `id` | `std::string` | 器材编号，**唯一**；1～16 位，首字符为大写字母或数字，其余字符为大写字母、数字或连字符 |
| `name` | `std::string` | 器材名称，非空；不能含竖线、Tab、换行、回车等控制字符；调用方需先去除首尾空格和 Tab |
| `category` | `std::string` | 器材类别，非空；字符约束与名称相同 |

节点采用自行实现的单链表结构，不保存借出状态：

```cpp
struct EquipmentNode {
    Equipment value;        // 数据域：器材记录
    EquipmentNode* next;    // 指针域：指向直接后继
};
```

`ProjectData` 同时持有器材链表和借用记录链表的头指针：

```cpp
struct ProjectData {
    EquipmentNode* equipmentHead = nullptr;
    EquipmentNode* loanHead = nullptr;
};
```

器材模块只修改 `equipmentHead` 指向的链表，并在删除器材前读取 `loanHead` 判断是否存在借用历史。单链表结构示意：

```text
equipmentHead
    |
    v
+----------------------+     +----------------------+     +------+
| A01 投影仪  投影     |     | A02 麦克风  音频     |     | ...  |
| next --------------------->| next --------------------->| null |
+----------------------+     +----------------------+     +------+
```

链表顺序就是调用 `addEquipment` 的插入顺序。查询、排序和统计使用的展示数据由其他模块产生，不改变这里保存的核心数据组织方式。

## 2. 函数与行为

| 函数 | 主要流程 | 返回结果 |
| --- | --- | --- |
| `addEquipment(data, item)` | 校验编号、名称、类别 → 按编号顺序查找重复 → 申请新结点 → 追加到链表尾部 | 成功返回 `None`；字段非法返回 `InvalidField`；编号重复返回 `DuplicateId` |
| `updateEquipment(data, id, name, category)` | 校验编号和新字段 → 按编号查找结点 → 只更新名称和类别 | 成功返回 `None`；字段非法返回 `InvalidField`；找不到返回 `EquipmentNotFound` |
| `removeEquipment(data, id)` | 校验编号 → 沿链表查找并记录前驱 → 检查该编号是否有任意借用记录 → 摘链并释放结点 | 成功返回 `None`；字段非法返回 `InvalidField`；找不到返回 `EquipmentNotFound`；有借用历史返回 `HasLoanHistory` |

实现中的约束：

- **编号建立后固定**，`updateEquipment` 不接受新的编号。
- **任何借用历史都会阻止删除**，包括已经归还的记录；只有从未产生借用记录的器材才能删除。
- 所有失败路径都在修改链表前返回，因此字段非法、编号重复、目标不存在或有借用历史时，链表内容保持不变。
- `addEquipment` 每次追加到表尾，需要从表头遍历到尾结点；`removeEquipment` 通过前驱指针处理“删除表头”和“删除中间/尾结点”两种情况。
- `clear` 在 [src/common.cpp](../../src/common.cpp) 中统一释放两条链表，并把两个头指针置空；在模块内删除单个结点时只释放被摘除的结点。

## 3. 状态与借用记录的关系

`Equipment` 不保存“在库/借出中/已逾期”，器材状态由借用记录和查询日期推导：

| 条件 | 状态 |
| --- | --- |
| 没有 `returnedOn` 为空的借用记录 | 在库 |
| 有一条未归还记录，且 `dueOn >= asOf` | 借出中 |
| 有一条未归还记录，且 `dueOn < asOf` | 已逾期 |

应还日期等于查询日期时仍算借出中。器材台账模块本身不计算状态，但删除操作使用“是否存在任何借用记录”这一规则来保护历史数据；查询、排序和统计由 [src/reports.cpp](../../src/reports.cpp) 完成，借出、归还和历史查询由 [src/loans.cpp](../../src/loans.cpp) 完成。

## 4. 边界情况与复杂度

| 情况 | 处理方式 |
| --- | --- |
| 空链表修改或删除 | 遍历结果为空，返回 `EquipmentNotFound` |
| 空链表新增第一件器材 | 新结点成为 `equipmentHead` |
| 删除唯一结点 | 头指针置空 |
| 删除表头 | 直接更新 `equipmentHead` |
| 删除中间或表尾 | 用前驱结点的 `next` 跨过目标结点 |
| 编号重复 | 返回 `DuplicateId`，不新增结点 |
| 编号 16 位 | 接受；17 位或含非法字符则拒绝 |
| 名称为空、空类别或含禁用字符 | 返回 `InvalidField` |

设器材数量为 n，则按编号查找、编号查重、尾插、删除和借用历史检查均为 O(n)；链表本身占用 O(n) 空间。当前 `ProjectData` 只保存头指针，没有尾指针，因此尾插需要额外遍历一次，这是为了保持公共数据结构简单的取舍。

## 5. 测试覆盖

单元测试位于 [tests/test_inventory.cpp](../../tests/test_inventory.cpp)，测试用例表见 [tests/cases-inventory.md](../../tests/cases-inventory.md)：

- 共 6 组用例、42 项断言；
- 覆盖新增、重复编号、字段校验、修改、删除表头/中间/表尾、空链表、唯一结点、16 位编号、数字开头且含连字符的编号；
- 覆盖“已归还历史同样禁止删除器材”和失败操作不改链表。

在 Windows MSVC 构建下执行 `test_inventory`，当前结果为 `通过 42 项，失败 0 项`。
