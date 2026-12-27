# 小组分工与贡献表

按 README 中的五人分工和 `main` 上可核对的提交更新。个人可继续补充自己实际完成的修改和测试，以及对应的提交链接。

| 成员 | 分工 | 已有产出与提交 |
| --- | --- | --- |
| @xiaoxiongx0805-lgtm | 主窗口与菜单、输入校验、模块集成 | [总体设计与演示流程](m1/system-design/xiaoxiongxiong.md)由 Codex 协助起草。仓库已有[文件导航](../README.md#文件导航)、[数据与接口约定](m1/data-and-api.md)、[公共头文件](../include/equipment/project_api.hpp)和[联调样例](../data/sample-v1.txt)。相关提交 `8e7dee5`、`3b20a00`、`ab22507`。补齐五人名单并将 README 入口调整为[小组设计目录](m1/system-design/)（`7e47f8d`、`9d84cf3`、`da6ba0b`）。 |
| @XieShuLeaf | 器材单链表、编号查重、器材增删改查 | 修复 MSVC 中文源码编译问题（`9087861`），扩充[台账边界测试](../tests/test_inventory.cpp)（`afe4616`），整理[台账测试用例表](../tests/cases-inventory.md)（`e6dd158`）；补充[器材台账 M1 模块设计](m1/system-design/XieShuLeaf.md)和[M2 数据结构说明](m2/equipment-ledger.md)（`57f167c`）。 |
| @rstqxq | 文件加载与保存、坏数据提示 | 现有[存储实现](../src/storage.cpp)和[测试](../tests/test_storage.cpp)由 @ElementaryEunectes 在 `cbbdbb8` 提交。个人提交及复测结果待补充。 |
| @ElementaryEunectes | 借用记录单链表、借出、归还、历史查询 | `b14257d` 提交[借还模块](../src/loans.cpp)、公共函数和借还测试。 `cbbdbb8` 补齐当前控制台版的台账、文件读写、统计、菜单和对应测试。 |
| @una-DmeuY | 排序、分类统计和逾期筛选 | M1 设计稿 [排序、分类统计与逾期筛选模块设计](m1/system-design/una-dmeuY.md)（AI 编程助手协助整理）；扩充[查询、排序与统计测试](../tests/test_reports.cpp)（空链表、同名稳定性、多条借用记录、排序后查询顺序，共 45 项断言，MSVC C++17 通过）；整理[测试用例表](../tests/cases-reports.md)；相关提交 `3a0b867`、`188316b`、`3c2325f`、`299e657`。 |

控制台版的实现归属以提交作者为准。后续接手模块的同学可在本表补上自己完成的代码变更、复测结果和对应提交。

## 下一步分工建议

按现有职责列出下一步可验收的成果，供小组确认。每位成员自行提交所负责模块的设计、修改和测试记录。

| 成员 | 下一步任务 | 验收方法 |
| --- | --- | --- |
| @xiaoxiongx0805-lgtm | 联调菜单、输入校验和各模块，整理 M2 演示步骤 | 从样例开始，完成新增、查询、修改、删除和保存重载，记录重启后看到的数据。 |
| @XieShuLeaf | 补充台账单链表设计，参与 Windows 打包 | 画出删除头结点和唯一结点时的指针变化，在干净目录验证程序能启动。 |
| @rstqxq | 补充文件读写设计和坏数据用例表 | 分别加载缺失文件、错误格式和有效文件，核对失败后原数据保留、保存重载后数据一致。 |
| @ElementaryEunectes | 补充借还状态设计，核对历史记录 | 重复归还时检查原归还日期不变，再次借出后能查到两次借用记录。 |
| @una-DmeuY | 将统计模块断言整理成测试用例表 | 列出到期当天与次日的筛选结果，核对分类数量和同名器材排序顺序。 |
