# 小组分工与贡献表

按 README 中的五人分工和 `main` 上可核对的提交更新。个人可继续补充自己实际完成的修改和测试，以及对应的提交链接。

| 成员 | 分工 | 已有产出与提交 |
| --- | --- | --- |
| @xiaoxiongx0805-lgtm | 主窗口与菜单、输入校验、模块集成 | M1 起草[总体设计与演示流程](m1/system-design/xiaoxiongxiong.md)，整理[文件导航](../README.md#文件导航)、[数据与接口约定](m1/data-and-api.md)、[公共头文件](../include/equipment/project_api.hpp)和[联调样例](../data/sample-v1.txt)（`3b20a00`、`ab22507` 等）。M2 修复加载失败后保存目标被提前改写的问题并补[保存路径回归](../tests/test_save_path.py)（`30069411`）。**M3 本人分工**：实现 Win32 桌面主窗口、菜单/快捷键、搜索筛选、按状态启用的操作按钮、表单校验、历史/统计只读窗口与公共 API 集成（[gui_main.cpp](../src/gui_main.cpp)，`2dbc0dde`）；修复顶层菜单空回车误退出并新增[菜单集成回归](../tests/test_console_menu.py)（`1867da69`）；整理自己的 M3 说明、测试用例与交付清单，并汇总课程模板报告。M3 编码、文档与本地复测由 DeepSeek Harness 编程助手辅助完成，详见开发日志。 |
| @XieShuLeaf | 器材单链表、编号查重、器材增删改查 | 修复 MSVC 中文源码编译问题（`9087861`），扩充[台账边界测试](../tests/test_inventory.cpp)（`afe4616`），整理[台账测试用例表](../tests/cases-inventory.md)（`e6dd158`）；补充[器材台账 M1 模块设计](m1/system-design/XieShuLeaf.md)和[M2 数据结构说明](m2/equipment-ledger.md)（`57f167c`）。 |
| @rstqxq | 文件加载与保存、坏数据提示 | 现有[存储实现](../src/storage.cpp)和[测试](../tests/test_storage.cpp)由 @ElementaryEunectes 在 `cbbdbb8` 提交。个人提交及复测结果待补充。 |
| @ElementaryEunectes | 借用记录单链表、借出、归还、历史查询 | `b14257d` 提交[借还模块](../src/loans.cpp)、公共函数和借还测试。 `cbbdbb8` 补齐当前控制台版的台账、文件读写、统计、菜单和对应测试。 |
| @una-DmeuY | 排序、分类统计和逾期筛选 | M1 设计稿 [排序、分类统计与逾期筛选模块设计](m1/system-design/una-dmeuY.md)（AI 编程助手协助整理）；扩充[查询、排序与统计测试](../tests/test_reports.cpp)（空链表、同名稳定性、多条借用记录、排序后查询顺序，共 45 项断言，MSVC C++17 通过）；整理[测试用例表](../tests/cases-reports.md)；相关提交 `3a0b867`、`188316b`、`3c2325f`、`299e657`。 |

控制台与桌面各模块的归属以提交作者为准。M3 中 @xiaoxiongx0805-lgtm 只更新自己的主窗口/菜单/校验/集成及文档记录；其他组员的分工与条目保持原样，由其本人维护。

## 分工建议与本人 M3 完成情况

按现有职责列出下一步可验收的成果，供小组确认。每位成员自行提交所负责模块的设计、修改和测试记录。

| 成员 | 下一步任务 | 验收方法 |
| --- | --- | --- |
| @xiaoxiongx0805-lgtm | M3：完成桌面主窗口/菜单、输入校验、模块集成、回归与文档 | 隔离样例副本的界面流程 56 个检查点通过；[M3 用例表](../tests/cases-integration.md)、[集成说明](m3/desktop-integration.md)、按课程模板编排的[设计报告](m3/report.pdf)已归档。 |
| @XieShuLeaf | 补充台账单链表设计，参与 Windows 打包 | 画出删除头结点和唯一结点时的指针变化，在干净目录验证程序能启动。 |
| @rstqxq | 补充文件读写设计和坏数据用例表 | 分别加载缺失文件、错误格式和有效文件，核对失败后原数据保留、保存重载后数据一致。 |
| @ElementaryEunectes | 补充借还状态设计，核对历史记录 | 重复归还时检查原归还日期不变，再次借出后能查到两次借用记录。 |
| @una-DmeuY | 将统计模块断言整理成测试用例表 | 列出到期当天与次日的筛选结果，核对分类数量和同名器材排序顺序。 |
