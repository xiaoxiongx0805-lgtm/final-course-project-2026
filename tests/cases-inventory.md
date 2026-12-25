# 测试用例表 —— 器材台账模块（@XieShuLeaf）

被测：`src/inventory.cpp`（`addEquipment` / `updateEquipment` / `removeEquipment`）、
`src/internal.hpp`（字段校验、查找与历史判断）、`src/common.cpp`（`clear`）
测试代码：`tests/test_inventory.cpp` —— 6 组用例、**42 项断言**

## 运行方式

```powershell
cmake -S . -B build
cmake --build build --config Release
cd build
ctest -C Release -R inventory --output-on-failure
```

也可以直接运行 `build\Release\test_inventory.exe`（Visual Studio 多配置生成器）。
该测试只使用内存中的链表数据，不依赖样例文件或临时文件。

当前结果：`通过 42 项，失败 0 项`，退出码 0。

## 用例表

### 1. 新增与编号查重

| 编号 | 测试项 | 输入 / 前置 | 预期结果 | 实测 |
|---|---|---|---|---|
| I-01 | 新增成功与尾插顺序 | 依次新增 A01、A02、A03 | 三次均返回 `None`；`line` 为 0；遍历顺序为 A01→A02→A03；尾结点 `next` 为空 | 通过 |
| I-02 | 编号格式非法 | `a01`、`-A01`、17 位 `ABCDEFGHIJKLMNOPQ` | 均返回 `InvalidField` | 通过 |
| I-03 | 重复编号 | 已存在 A01，再次新增 A01 | 返回 `DuplicateId` | 通过 |
| I-04 | 文本字段非法 | 名称为空、名称含竖线、类别含 Tab、名称带前导空格 | 均返回 `InvalidField` | 通过 |
| I-05 | 失败的新增不改变链表 | 上述非法输入执行后 | 器材结点数仍为 3，链表顺序不变 | 通过 |

### 2. 修改

| 编号 | 测试项 | 输入 / 前置 | 预期结果 | 实测 |
|---|---|---|---|---|
| I-06 | 修改名称与类别 | 对 A02 把名称改为“无线麦克风二代”、类别改为“音频设备” | 返回 `None`；名称、类别更新；编号仍为 A02 | 通过 |
| I-07 | 修改不存在的器材 | 编号 A99（格式合法） | 返回 `EquipmentNotFound` | 通过 |
| I-08 | 修改字段非法 | 名称为空、类别含竖线 | 返回 `InvalidField` | 通过 |
| I-09 | 失败的修改不改变字段 | 上述非法修改执行后 | A02 的名称、类别保持原值 | 通过 |

### 3. 删除与借用历史限制

| 编号 | 测试项 | 输入 / 前置 | 预期结果 | 实测 |
|---|---|---|---|---|
| I-10 | 删除中间结点 | 链表为 A01→A02→A03，删除 A02 | 返回 `None`；剩余 A01→A03，A01 的 `next` 指向 A03 | 通过 |
| I-11 | 删除尾结点 | 当前链表为 A01→A03，删除 A03 | 返回 `None`；剩余 A01，其 `next` 为空 | 通过 |
| I-12 | 删除不存在的器材 | 编号 A99 | 返回 `EquipmentNotFound` | 通过 |
| I-13 | 删除编号非法 | 编号 `a01` | 返回 `InvalidField` | 通过 |
| I-14 | 存在未归还借用记录 | 重新加入 A02，构造一条 A02 的未归还借用记录后删除 A02 | 返回 `HasLoanHistory`；链表仍为 A01→A02 | 通过 |
| I-15 | 删除头结点 | 当前链表为 A01→A02，删除 A01 | 返回 `None`；链表剩下 A02 | 通过 |
| I-16 | 存在已归还借用记录 | A02 有一条已填写归还日期的历史记录时删除 A02 | 返回 `HasLoanHistory`，器材仍保留 | 通过 |
| I-17 | 无历史记录可删除 | 删除没有借用历史的 A01 | 返回 `None`，器材被摘除 | 通过 |
| I-18 | `clear` 释放并清空 | 器材链表和借用链表均非空时调用 `clear` | `equipmentHead`、`loanHead` 均为空 | 通过 |

### 4. 空链表、唯一结点与边界输入

| 编号 | 测试项 | 输入 / 前置 | 预期结果 | 实测 |
|---|---|---|---|---|
| I-19 | 空链表修改、删除 | 空 `ProjectData` 上修改 A01、删除 A01 | 均返回 `EquipmentNotFound` | 通过 |
| I-20 | 新增第一件并删除唯一结点 | 空链表中新增 A01，再删除 A01 | 新增返回 `None`；删除返回 `None`；删除后头指针为空 | 通过 |
| I-21 | 16 位编号边界 | 新增编号 `ABCDEFGHIJKLMNOP` | 返回 `None`；可正常删除，删除后链表为空 | 通过 |
| I-22 | 空类别 | 新增时类别为空串 | 返回 `InvalidField` | 通过 |
| I-23 | 数字开头、含连字符的编号 | 新增编号 `1-A` | 返回 `None`，编号格式被接受 | 通过 |
