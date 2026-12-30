# 社团器材借还与逾期管理系统

上海大学 · 高级语言程序设计 · 2026 年期末课程设计

**C++17　|　Win32　|　手写单链表　|　本地 TXT 文件　|　Windows**

社团活动前，管理员需要知道哪些器材可以借、哪些已超期未还。活动结束后，还要能查清同一件器材由谁借过、何时归还。系统用器材编号关联台账和借用历史，提供 Windows 桌面版与控制台版。两种入口读写同一格式的本地文件，无需联网或安装数据库。

[程序验收记录](docs/m3/acceptance.md) · [开发日志](docs/dev-log.md) · [分工与提交依据](docs/contributions.md) · [调试案例](docs/m3/debug-cases.md) · [样例数据](data/sample-v1.txt)

![样例台账：12 月 6 日的四件器材](docs/m3/images/01-main-overview.png)

## 1. 快速验证借还与逾期

使用随附的 Windows 运行包时，解压后双击 `equipment_loan_gui.exe`。从源码运行时，先按第 4 节编译。请在可写目录复制一份 [sample-v1.txt](data/sample-v1.txt)，将副本命名为 `demo.txt`。程序可能自动打开原样例，操作前请按 **Ctrl+O** 选择副本并核对标题。

| 操作 | 应看到的结果 |
|---|---|
| 打开副本，将查询日期设为 2026-12-06 | 4 件器材、3 条借用记录。A01、A04 在库，A02 逾期，A03 借出中。 |
| 在“全部状态”下选中 A01，登记 U04 于 2026-12-06 借出，应还日为 2026-12-08 | A01 显示借出中，不能再次借出。 |
| 先查 2026-12-08，再查 2026-12-09 | 应还日当天仍为借出中，次日变为已逾期。 |
| 将 A01 归还日填为 2026-12-09，按 Ctrl+S 保存 | A01 恢复在库，标题末尾表示未保存的星号消失。 |
| 关闭并重新打开同一副本，查看 A01 的借用历史 | 借用人 U04、借出日、应还日和实际归还日均保留。 |

控制台版运行 `equipment_loan.exe` 后选择 1 加载、2 查询、3 至 5 增改删、6 至 8 借还与历史、9 排序、10 统计、11 设置查询日期、12 保存、0 退出。有未保存修改时，只有输入大写 `Y` 才确认放弃。

## 2. 功能与业务规则

| 模块 | 使用说明 |
|---|---|
| 文件 | 打开并校验台账，保存时写回当前文件。加载失败保留原数据与路径。 |
| 器材 | 按编号或名称查询，新增、编辑或删除器材。编号唯一，已有借用记录的器材不能删除。 |
| 排序与统计 | 按编号、名称或类别升降序排列，按类别统计在库、借出中和已逾期数量。 |
| 借还 | 借出时填写借用人代号、借出日期、应还日期。归还时填写实际归还日期。系统拒绝重复借出和重复归还。 |
| 逾期与历史 | 按查询日期筛选逾期器材，按编号查看历次借还记录。 |

无未还记录时器材在库。有未还记录时，应还日当天仍属借出中，次日起算逾期。查询日期只改变当前未还记录的判断基准，不能还原历史库存。

例如，样例中的 A04 补光灯已归还，可以再次借出。它仍有关联历史，所以不能直接删除。同一编号最多有一条未还记录，程序不逐对检查已归还历史的日期区间是否重叠。

<details>
<summary>查看借出、历史、分类统计与逾期筛选截图</summary>

| 借出登记 | 借用历史 |
|---|---|
| ![登记表单](docs/m3/images/03-borrow-form.png) | ![历史记录](docs/m3/images/04-history.png) |

| 分类统计 | 逾期筛选 |
|---|---|
| ![统计表](docs/m3/images/05-statistics.png) | ![筛选结果](docs/m3/images/08-filter-overdue.png) |

[全部截图](docs/m3/images/)取自 12 月 28 日的集成测试，其中部分画面使用新增 A05 后的副本。后续版本调整了标题与窄窗口布局。

</details>

## 3. 数据结构与文件格式

```mermaid
flowchart TD
    A[Win32 桌面窗口] --> C[C++ 公共接口]
    B[控制台菜单] --> C
    C --> D[器材管理]
    C --> E[借还管理]
    C --> F[查询排序与统计]
    C --> G[文件读写]
    D --> H[器材单链表]
    E --> I[借用记录单链表]
    F --> H
    F --> I
    G --> H
    G --> I
    G --> J[本地 TXT 文件]
```

两条手写单链表通过器材编号关联。排序采用稳定归并排序，直接重新连接器材结点。列表和统计表由查询结果生成，不单独保存状态。

| 模块 | 关键实现 |
|---|---|
| [公共接口](include/equipment/project_api.hpp)与[基础函数](src/common.cpp) | `ProjectData` 持有两条链表的头指针，`clear` 逐个释放结点。 |
| [器材台账](src/inventory.cpp) | 新增前查重，删除时区分首结点与其他结点。 |
| [借还历史](src/loans.cpp) | 借出追加记录，归还填写未还结点的 `returnedOn`，保留历史。 |
| [查询与统计](src/reports.cpp) | 查询和统计共用状态判定，归并时同键优先取左段。 |
| [文件读写](src/storage.cpp) | 先校验临时链表。保存时独占创建暂存目录，写入、刷新和关闭均成功后才替换原件。 |
| [桌面入口](src/gui_main.cpp)与[控制台入口](src/main.cpp) | 处理输入、文件切换与未保存提醒。 |

UTF-8 文本按竖线分隔。器材行依次为编号、名称、类别。借用行依次为器材编号、借用人代号、借出日期、应还日期、实际归还日期。未归还时最后一个字段留空，保留末尾竖线。样例中的代号均为虚构数据。

```text
EQUIPMENT_LOAN_V1
[EQUIPMENT]
A01|便携投影仪|投影
A02|无线麦克风|音频
A03|相机三脚架|摄影
A04|补光灯|摄影
[LOANS]
A02|U01|2026-12-01|2026-12-05|
A03|U02|2026-12-03|2026-12-10|
A04|U03|2026-12-01|2026-12-04|2026-12-04
```

[数据字段与接口](docs/m1/data-and-api.md) · [器材结构](docs/m2/equipment-ledger.md) · [借还设计](docs/m2/loans-history.md) · [桌面开发说明](docs/m3/desktop-development.md)

## 4. 从源码编译与运行

在可写的英文路径中解压源码，进入仓库根目录打开 PowerShell。以下命令已在 Windows 64 位、MinGW g++ 16.2.0、CMake 4.5.2 和 Ninja 环境验证。请将 g++、windres、cmake、ninja 加入 PATH。完整自动化测试还需要 Python 3，须在配置 CMake 前可用。

```powershell
cmake -S . -B out -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build out --parallel 6
.\out\equipment_loan_gui.exe
```

在仓库根目录运行 `.\out\equipment_loan.exe` 可打开控制台版。请避免同时用两个程序修改同一台账。

<details>
<summary>不用 CMake 时，使用 MinGW 直接编译两个程序</summary>

```powershell
New-Item -ItemType Directory -Force build | Out-Null
windres -I src src/gui.rc -O coff -o build/gui_res.o
g++ -std=c++17 -O2 -static -Iinclude src/common.cpp src/inventory.cpp src/storage.cpp src/loans.cpp src/reports.cpp src/gui_main.cpp build/gui_res.o -mwindows -municode -o build/equipment_loan_gui.exe -lcomctl32 -lcomdlg32 -lshell32 -lole32 -luuid -lgdi32
g++ -std=c++17 -O2 -static -Iinclude src/common.cpp src/inventory.cpp src/storage.cpp src/loans.cpp src/reports.cpp src/main.cpp -o build/equipment_loan.exe
```

生成的程序位于 `build` 目录。这组命令只编译应用程序，下面的 CTest 命令使用的是 CMake 生成的 `out` 目录。

</details>

## 5. 测试与验收

在仓库根目录执行以下命令。

```powershell
ctest --test-dir out --output-on-failure
```

2026 年 12 月 30 日从 [089a023](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/089a0234f9354432b2117d28bc5b088dfdcfb43d) 导出源码重新构建，**CTest 10 组全部通过**。下表是同一轮测试的分项结果。

| 范围 | 结果 | 检查内容 |
|---|---|---|
| 五组 C++ 测试 | 254 项断言通过 | [借还](tests/cases-loans.md) 104、[台账](tests/cases-inventory.md) 42、[存储](tests/test_storage.cpp) 31、[统计](tests/cases-reports.md) 49、[完整流程](tests/test_flow.cpp) 28 |
| 四组 Python 回归 | 25 个用例通过，无预期失败 | [菜单](tests/test_console_menu.py) 10、[路径](tests/test_save_path.py) 3、[加载](tests/test_storage_load.py) 6、[保存](tests/test_storage_save.py) 6 |
| [Win32 窗口测试](tests/test_gui_layout.cpp) | 1 组通过 | 两组 DPI 参数、8 次窗口宽度检查，以及样例加载和按编号搜索 |

曾经出现过保存台账时误覆盖同名暂存文件的问题。现在预先放入 `A.txt.tmp` 文件或目录后保存，原有内容均保留。占满 64 个候选位置时，程序报告失败并保留未保存修改。详见[存储对照测试](tests/cases-storage.md)与[集成测试](tests/cases-integration.md)。

界面采用系统级 DPI 缩放。布局参数测试未覆盖实际跨屏移动，也未在另一台未安装开发工具的电脑上验证运行包。

## 6. 小组成员与开发过程

| GitHub 账号 | 主要工作 |
|---|---|
| xiaoxiongx0805-lgtm | 总体设计、仓库管理、桌面窗口、菜单校验、模块集成及验收，组织存储与编码修复 |
| XieShuLeaf | 器材台账设计、边界测试、MSVC 编译修复 |
| rstqxq | 文件读写设计、异常样例、加载与保存回归测试 |
| ElementaryEunectes | 借还与历史查询，控制台及其他核心模块初始实现 |
| una-DmeuY | 排序、分类统计与逾期筛选设计及边界测试 |

[个人设计稿](docs/m1/system-design/) · [分工与贡献表](docs/contributions.md) · [按时间倒序的开发日志](docs/dev-log.md)

| 阶段 | 主要成果 | 版本 |
|---|---|---|
| M1 | 场景、数据结构、接口、功能模块和样例 | [m1-design](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/tree/m1-design) |
| M2 | 单链表、文件管理、查询、增删改及借还 | [m2-core](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/tree/m2-core) |
| M3 | 桌面集成、存储与编码修复、回归测试、验收记录 | [程序验收 089a023](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/089a0234f9354432b2117d28bc5b088dfdcfb43d) |

## 7. AI 使用说明

Codex 和 DeepSeek Harness 参与了部分设计、界面与菜单实现、测试、排错和文档整理。[b14605a](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/b14605a) 还包含 Codex 辅助修改的存储暂存流程、关闭错误检查、公共文本校验和中文路径处理。各项工作与提交的对应关系见[贡献表](docs/contributions.md)，完整的AI使用声明及原创性声明见课程报告文末。
