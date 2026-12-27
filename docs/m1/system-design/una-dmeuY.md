# M1 模块设计：排序、分类统计与逾期筛选

本文对应 @una-DmeuY 的 M1 分工，记录社团器材借还系统中报表模块（`src/reports.cpp`）的职责、数据与状态约定、算法、边界条件和测试设计。公共数据结构与函数声明以 [C++17 公共头文件](../../../include/equipment/project_api.hpp) 为准；数据字段、文件格式和模块接口见 [M1 数据字段、文件格式与 C++ 接口](../data-and-api.md)；总体流程见 [总体设计与集成方案](xiaoxiongxiong.md)。

## 1. 职责与边界

| 本模块负责 | 说明 |
| --- | --- |
| 台账查询与状态筛选 | `queryEquipment`：按编号或名称关键字匹配，按全部、在库、借出中、已逾期筛选；逾期筛选是本分工的重点入口。 |
| 台账排序 | `sortEquipment`：按编号、名称或类别对器材单链表做稳定排序，支持升序和降序。 |
| 分类统计 | `countByCategory`：按类别输出在库、借出中、已逾期的数量。 |
| 状态推导 | 从器材当前未归还的借用记录和查询日期计算在库、借出中、已逾期。 |

本模块不负责新增、修改、删除器材（`inventory.cpp`）、借出、归还和历史查询（`loans.cpp`）以及文件加载与保存（`storage.cpp`）。查询和统计只读 `ProjectData`；排序只重接器材链表的节点指针，不修改借用记录链表，也不复制或新增节点。

## 2. 数据与状态约定

涉及字段：

| 结构 | 字段 | 本模块用途 |
| --- | --- | --- |
| `Equipment` | `id`、`name`、`category` | 关键字匹配、排序键、统计分组 |
| `Loan` | `equipmentId`、`dueOn`、`returnedOn` | 找到器材当前未归还的借用记录，判断是否逾期 |
| `EquipmentRow` | `item`、`status`、`dueOn` | 查询结果的一行：器材副本、推导状态和当前应还日期 |
| `CategoryCount` | `category`、`available`、`borrowed`、`overdue` | 分类统计结果 |

状态不是 `Equipment` 的持久字段，而是每次调用时按“当前未归还记录 + 查询日期”推导：

| 条件 | 状态 |
| --- | --- |
| 该器材没有 `returnedOn` 为空的借用记录 | 在库（`Available`） |
| 有未归还记录，且 `dueOn >= asOf` | 借出中（`Borrowed`） |
| 有未归还记录，且 `dueOn < asOf` | 已逾期（`Overdue`） |

- 因此 **应还日期等于查询日期的当天仍算借出中**，只有严格早于 `asOf` 才算逾期。
- 已归还的历史记录（`returnedOn` 非空）不参与当前状态；同一器材可以有多条历史记录，但最多有一条未归还记录。
- 日期统一为 `YYYY-MM-DD`，由公共函数 `isValidDate` 校验；合法日期的字符串字典序就是日期先后顺序。
- `asOf` 是查询日期。`queryEquipment` 在 `asOf` 非空时校验其合法性；`Borrowed` 和 `Overdue` 筛选必须提供非空 `asOf`。`countByCategory` 始终要求合法 `asOf`。空链表、关键字无匹配和逾期清单为空都返回成功，不是错误。
- `All` / `Available` 在 `asOf` 为空时也可执行；此时有未归还记录的器材只能显示为借出中，无法区分是否已逾期。正常运行时界面会通过菜单 11 或启动时的当天日期提供有效的 `asOf`。

## 3. 功能模块图

```mermaid
flowchart LR
    UI["控制台菜单 / 后续 Qt 界面"] --> Q["queryEquipment"]
    UI --> S["sortEquipment"]
    UI --> C["countByCategory"]

    Q --> ST["statusWithDate"]
    C --> ST
    ST --> AL["findActiveLoan<br/>按 equipmentId 且 returnedOn 为空"]
    AL --> L["ProjectData.loanHead"]

    Q --> E["ProjectData.equipmentHead"]
    C --> E
    S --> MS["mergeSortNodes<br/>稳定单链表归并排序"]
    MS --> E

    Q --> R["vector&lt;EquipmentRow&gt;"]
    C --> CC["vector&lt;CategoryCount&gt;"]

    V["isValidDate 公共校验"] --> Q
    V --> C
```

- `queryEquipment` 先按关键字和筛选条件遍历器材，再为每件器材调用 `statusWithDate`，最后按当前链表顺序写入 `EquipmentRow` 向量。
- `countByCategory` 对每件器材调用 `statusWithDate`，用 `std::map` 按类别归并三列计数。
- `sortEquipment` 只改变 `equipmentHead` 的节点顺序；查询和统计随后按新顺序遍历，因此排序会影响下一次查询结果的顺序。

## 4. 函数接口与返回值

| 函数 | 输入 | 输出 | 主要行为 |
| --- | --- | --- | --- |
| `queryEquipment` | `data`、`keyword`、`filter`、`asOf`、输出参数 `rows` | `Result` | 按关键字和状态筛选器材，返回 `EquipmentRow` 副本 |
| `sortEquipment` | `data`、`key`、`order` | 无 | 原地稳定排序 `equipmentHead` |
| `countByCategory` | `data`、`asOf`、输出参数 `counts` | `Result` | 按类别汇总在库、借出中、已逾期数量 |

### 4.1 查询与逾期筛选

- 关键字为空时匹配全部器材；非空时在 `id` 或 `name` 中做子串匹配，区分大小写，不匹配 `category`。
- 筛选值与状态推导一一对应：

| `StatusFilter` | 保留条件 |
| --- | --- |
| `All` | 关键字匹配的全部器材 |
| `Available` | 当前没有未归还记录 |
| `Borrowed` | 当前有未归还记录，且未被判为逾期 |
| `Overdue` | 当前有未归还记录，且 `dueOn < asOf` |

- `Borrowed` 和 `Overdue` 互斥；`Borrowed` 不含逾期项，查看全部借出（含逾期）应使用 `All`，或按状态列合并展示。
- 查询日期校验：
  - `asOf` 非空但不是合法日期：返回 `Error::InvalidDate`，保留调用方原有的 `rows`。
  - `filter` 为 `Borrowed` 或 `Overdue` 且 `asOf` 为空：返回 `Error::InvalidDate`，保留 `rows`。
  - 校验通过后先清空 `rows` 再填充；无匹配时返回 `Error::None` 和空向量。
- 结果顺序为当前器材链表顺序。先调用 `sortEquipment` 再查询，逾期清单和普通查询都会按排序后的顺序返回。

### 4.2 排序

- `SortKey` 当前支持 `Id`、`Name`、`Category`；`SortOrder` 支持 `Ascending`、`Descending`。
- 比较使用 `std::string` 的字典序，也就是字符的字节序；中文类别和名称按 UTF-8 字节序比较，不按拼音。该规则与公共头文件、测试用例和文件格式约定一致。
- 排序函数不返回错误码。空链表和单节点链表没有可比较项，直接返回，不崩溃。
- 排序后仍然只有原来的 `EquipmentNode` 节点，只是 `next` 指针被重接；`LoanNode` 链表不受影响，接口返回的 `Equipment` 副本也不受影响。

### 4.3 分类统计

- `countByCategory` 要求 `asOf` 为合法日期；`asOf` 为空或非法时返回 `Error::InvalidDate`，保留调用方原有的 `counts`。
- 每件器材只能进入 `available`、`borrowed`、`overdue` 中的一列，三列互斥；因此每行三列之和等于该类别器材总数。
- 统计结果按类别字符串升序排列，类别匹配按完整字符串进行。
- 成功时先清空 `counts` 再填充；没有器材时返回 `Error::None` 和空向量。

## 5. 逾期筛选设计

逾期筛选没有单独的公共函数，入口是：

```cpp
queryEquipment(data, keyword, StatusFilter::Overdue, asOf, rows);
```

核心判定位于 `statusWithDate`：

```cpp
const LoanNode* active = findActiveLoan(data, id);
if (active == nullptr) {
    return Status::Available;
}
if (!asOf.empty() && active->value.dueOn < asOf) {
    return Status::Overdue;
}
return Status::Borrowed;
```

- **严格小于**：`dueOn == asOf` 时返回 `Borrowed`，到期当天不算逾期；`dueOn < asOf` 才是 `Overdue`。
- 只考虑 `returnedOn` 为空的记录；已归还记录只是历史，不使器材保持逾期。
- 在库器材、已归还器材和没有应还日期的异常记录不会进入逾期清单。
- 逾期筛选与关键字条件叠加；结果保持当前器材链表顺序，因此会受此前排序影响。
- 查询日期为空或非法时返回 `InvalidDate`，而不是默默当作“没有逾期”。
- 分类统计中同样使用这条判定：逾期器材进入 `overdue` 列，不再计入 `borrowed` 列。

样例数据（查询日期 `2026-12-06`）的边界：

| 器材 | 未归还记录应还日期 | 查询日期 | 状态 |
| --- | --- | --- | --- |
| A01 | 无 | 2026-12-06 | 在库 |
| A02 | 2026-12-05 | 2026-12-06 | 已逾期 |
| A02 | 2026-12-05 | 2026-12-05 | 借出中（到期当天） |
| A03 | 2026-12-10 | 2026-12-06 | 借出中 |
| A04 | 已归还（归还日期 2026-12-04） | 2026-12-06 | 在库 |

## 6. 排序算法说明

### 6.1 算法选择

`sortEquipment` 使用**单链表上的稳定归并排序**（top-down 递归归并）：

1. 用快慢指针找到中点，把链表断开为左右两半；
2. 递归排序左右两半；
3. 用带头节点的合并过程把两个有序链表合并成一个有序链表。

选择归并排序的原因：

- 单链表不支持随机访问，归并排序只需要顺序遍历和重连 `next` 指针，不需要数组式随机访问；
- 时间复杂度为 O(n log n)，比插入排序的最坏 O(n²) 更稳定，后续器材数量增加时仍可用；
- 合并时可以让关键字相等的节点保持原有相对顺序，满足“相同排序值”的稳定性要求；
- 不需要复制的 `Equipment` 临时数组，没有或只有很少额外节点开销。

### 6.2 稳定性

合并两个有序段时，只有“右边节点严格排在左边节点之前”才取右边节点；相等时取左边节点：

```cpp
if (before(right->value, left->value, key, order)) {
    // 取 right
} else {
    // 取 left（相等也取 left）
}
```

左右两半在递归中已经稳定，因此合并后所有关键字相等的节点保持原始相对顺序。升序和降序都成立：降序只是把严格比较方向反过来，相等仍然是“不严格在前”，不会交换元素。

### 6.3 比较规则与边界

| 排序键 | 比较内容 | 说明 |
| --- | --- | --- |
| `Id` | `Equipment::id` | 编号唯一；相等仅作稳定兜底 |
| `Name` | `Equipment::name` | 按字符串字节序比较，不按拼音 |
| `Category` | `Equipment::category` | 同类器材保持原顺序 |

- `head == nullptr` 或只有一个节点时直接返回。
- 排序只改 `equipmentHead`，节点地址和 `EquipmentNode` 数量不变；不修改 `loanHead`。
- 重复调用排序会得到同一顺序；相同键的节点仍按当前相对顺序稳定排列。
- 当前公共接口只定义三个排序键，不包含按状态或按应还日期排序。若后续界面需要这两个排序键，需要小组确认后扩展 `SortKey` 并同步 `docs/m1/data-and-api.md`。

## 7. 分类统计设计

- 数据来源是 `ProjectData.equipmentHead` 和 `loanHead`，每个类别生成一条 `CategoryCount`。
- 分类使用 `std::map<std::string, CategoryCount>`：类别字符串作为键，天然去重，并按字符串升序输出。
- 计数使用 `statusWithDate` 的结果，`available`、`borrowed`、`overdue` 三列互斥；逾期不重复计入借出。
- 与需求中的“在库和借出数量”相比，本设计增加了独立的“已逾期”列，接口约定见 [数据与接口约定](../data-and-api.md#函数接口与分工)。界面既可直接显示三列，也可以把 `borrowed + overdue` 作为“借出总数”显示。
- 复杂度：每件器材都要遍历借用记录寻找未归还记录，最坏 O(E·L)（E 为器材数、L 为借用记录数），再加按类别归并的 O(E log K)。课程规模下足够；如果数据量明显增大，可预先建立“器材编号 → 当前未归还记录”的索引再统计。
- 统计不修改链表，结果中的类别和计数都是值拷贝，排序或重新加载后旧结果不会悬挂。

## 8. 边界条件与测试设计

测试代码为 [tests/test_reports.cpp](../../../tests/test_reports.cpp)，现为 8 组用例，覆盖查询、排序、统计；完整用例清单见 [测试用例表](../../../tests/cases-reports.md)。用户分工要求的三个必测边界如下：

| 要求 | 场景 | 输入与预期 | 现有测试 |
| --- | --- | --- | --- |
| 相同排序值 | 多个器材关键字相同 | 三个器材按类别排序：`B02(音频)`、`B01(投影)`、`B03(音频)`；升序为 `B01,B02,B03`，降序为 `B02,B03,B01`，两个“音频”保持原相对顺序 | [test_reports.cpp 第 104–119 行](../../../tests/test_reports.cpp#L104-L119) |
| 空结果 | 关键字或筛选没有匹配 | `a0`（大小写不匹配）、`NOPE`、关键字与筛选叠加无匹配时，返回 `Error::None` 且 `rows` 为空 | [第 73–78 行](../../../tests/test_reports.cpp#L73-L78)、[第 89–90 行](../../../tests/test_reports.cpp#L89-L90) |
| 到期当天 | 应还日期等于查询日期 | A02 应还 `2026-12-05`：查询 `2026-12-05` 时逾期结果为空；查询 `2026-12-06` 时出现 A02；查询 `2026-12-11` 时 A03 也进入逾期 | [test_reports.cpp 第 59–64 行](../../../tests/test_reports.cpp#L59-L64) |

其他已经覆盖的边界：

| 场景 | 预期 | 现有测试 |
| --- | --- | --- |
| 借出中与逾期互斥 | `Borrowed` 只返回 A03，`Overdue` 只返回 A02 | [test_reports.cpp 第 52–57 行](../../../tests/test_reports.cpp#L52-L57) |
| 关键字匹配规则 | 只匹配编号或名称的子串，区分大小写，不匹配类别 | [test_reports.cpp 第 67–78 行](../../../tests/test_reports.cpp#L67-L78) |
| 日期校验与输出保留 | 非法日期或逾期缺日期返回 `InvalidDate`，原 `rows` 不被清空；统计失败时原 `counts` 不被清空 | [第 80–90 行](../../../tests/test_reports.cpp#L80-L90)、[第 152–154 行](../../../tests/test_reports.cpp#L152-L154) |
| 排序后链表完整性 | 名称升序、长度不变，相同类别稳定性在降序时仍成立 | [test_reports.cpp 第 93–124 行](../../../tests/test_reports.cpp#L93-L124) |
| 分类统计三列与类别升序 | 投影、摄影、音频等类别分别统计；查询日期变化时“借出中/已逾期”切换；到期当天仍算借出中 | [test_reports.cpp 第 126–155 行](../../../tests/test_reports.cpp#L126-L155) |

上述建议的五类边界已在 [6]–[8] 组测试中补充：空链表/单节点排序、空器材链表统计、同名器材升序/降序稳定性、同一器材多条借用记录（含到期当天与次日）、排序后逾期结果的顺序。当前 `test_reports.cpp` 共 45 项断言，在 MSVC C++17 下全部通过；完整用例见 [测试用例表](../../../tests/cases-reports.md)。

## 9. 样例数据与联调步骤

[样例文件](../../../data/sample-v1.txt) 的设计查询日期为 `2026-12-06`：

| 编号 | 名称 | 类别 | 当前情况 | 2026-12-06 状态 |
| --- | --- | --- | --- | --- |
| A01 | 便携投影仪 | 投影 | 无借用记录 | 在库 |
| A02 | 无线麦克风 | 音频 | 未归还，应还 2026-12-05 | 已逾期 |
| A03 | 相机三脚架 | 摄影 | 未归还，应还 2026-12-10 | 借出中 |
| A04 | 补光灯 | 摄影 | 已归还（2026-12-04） | 在库 |

联调时：

1. 加载 `data/sample-v1.txt`，用菜单 11 把查询日期设为 `2026-12-06`；
2. 菜单 2 选择筛选 4（已逾期），应只显示 A02；
3. 把查询日期改为 `2026-12-05`，逾期清单应为空（A02 到期当天仍算借出中）；
4. 菜单 10 分类统计：投影在库 1；音频逾期 1；摄影在库 1、借出中 1。类别按字符串字节序输出；
5. 菜单 9 按类别升序排序后，摄影类中的 A03、A04 保持原来的相对顺序。

主程序启动时的查询日期是当天日期（见 `src/main.cpp` 的 `todayString()`），所以复现样例数据时要用菜单 11 设置查询日期。

## 10. 与主程序、界面和其他模块的集成

- 菜单 2「查看器材台账」：调用 `queryEquipment`，筛选 1–4 分别对应 `All`、`Available`、`Borrowed`、`Overdue`；查询日期使用菜单 11 设置的 `asOf`。返回空向量时显示“未找到匹配器材”。
- 菜单 9「排序」：把字段 1/2/3 映射到 `SortKey::Id/Name/Category`，方向 1/2 映射到 `SortOrder::Ascending/Descending`，调用 `sortEquipment` 后重新查询台账。
- 菜单 10「分类统计」：调用 `countByCategory`，按 `available/borrowed/overdue` 三列显示，并可显示三类合计。
- 菜单 11「设置查询日期」：用 `isValidDate` 校验；非法日期保持原查询日期不变。
- 借出（菜单 6）和归还（菜单 7）只改借用记录链表；下一次查询或统计时重新推导状态，不需要额外维护“逾期”字段。历史记录由 `getLoanHistory` 读取。
- 后续 Qt 界面通过同一套函数取数：`EquipmentRow::status` 用于状态文字和颜色，`EquipmentRow::dueOn` 用于应还日期列；筛选按钮映射到 `StatusFilter`，排序控件映射到 `SortKey`/`SortOrder`。查询和统计返回的都是副本，界面刷新时重新调用即可。
- 并发与修改：本模块不持有独立缓存；如果其他模块修改了器材或借用记录，界面应重新调用查询/统计，不能直接复用旧的 `EquipmentRow` 或 `CategoryCount`。

## 11. 设计取舍与后续可扩展点

- **状态推导而非存储**：不把“借出中/已逾期”写进器材结构，避免查询日期变化后状态失效，也避免与借用记录不同步。代价是每次查询和统计都要扫描借用记录。
- **逾期判定放在查询层**：`queryEquipment` 复用统一的 `statusWithDate`，逾期筛选、台账状态和分类统计使用同一条规则，不出现三处各判一次导致边界不一致。
- **统计三列互斥**：满足“在库/借出数量”需求的同时，把逾期单列出来；界面如需“借出总数”，用 `borrowed + overdue` 展示。
- **排序键边界**：当前只支持公共接口定义的编号、名称、类别。如果界面验收需要按状态或应还日期排序，应作为接口变更在小组内确认，并同步更新 `data-and-api.md` 和 UI 映射。
- **数据量增长时**：查询和统计里的 `findActiveLoan` 目前对每件器材扫描借用记录。可考虑预建活动借用索引，或把状态计算集中到一次遍历；这不影响当前接口。
- **空链表**：查询、统计和排序均应把空链表视为正常输入，返回成功和空结果，避免把“没有数据”误报为错误。

> 本设计稿由 AI 编程助手根据仓库现有的 `project_api.hpp`、`src/reports.cpp`、`tests/test_reports.cpp` 和样例数据协助整理，供 @una-DmeuY 核对、补充和按课程要求提交；AI 的用途和修改情况请在最终报告中如实说明。
