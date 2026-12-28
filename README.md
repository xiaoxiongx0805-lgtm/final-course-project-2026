# 2026 期末课程设计
**组员记得将自己的设计稿填在 [总体设计与集成方案](docs/m1/system-design)中！！！！**

高级语言程序设计课程小组项目。拟定题目为 **社团器材借还与逾期管理系统**。

## 文件导航

| 我想查什么 | 去哪里看 |
| --- | --- |
| 项目怎么操作，界面和模块怎么安排 | [总体设计与集成方案](docs/m1/system-design) |
| 器材和借用记录有哪些字段，数据文件怎么读写 | [数据字段与文件格式](docs/m1/data-and-api.md#数据字段) |
| 各模块怎么调用同一套 C++ 函数 | [函数接口与分工](docs/m1/data-and-api.md#函数接口与分工) · [C++17 公共头文件](include/equipment/project_api.hpp) |
| 联调时用哪个文件，怎么检查借还和逾期 | [样例数据](data/sample-v1.txt) · [完整流程演示](docs/m1/system-design/xiaoxiongxiong.md#完整流程演示) |
| 新增源码、测试或开发日志时放在哪里 | [仓库目录与文件归属](docs/m1/data-and-api.md#仓库目录与文件归属) |
| 器材台账模块的设计、数据结构与测试 | [M1 设计稿](docs/m1/system-design/XieShuLeaf.md) · [M2 数据结构说明](docs/m2/equipment-ledger.md) · [台账测试用例表](tests/cases-inventory.md) |
| 排序、分类统计与逾期筛选的设计和测试 | [M1 设计稿](docs/m1/system-design/una-dmeuY.md) · [统计测试用例表](tests/cases-reports.md) |
| M3 桌面界面、集成实现、个人归档 | [桌面集成与归档说明](docs/m3/desktop-integration.md) · [设计报告 PDF](docs/m3/report.pdf) · [个人归档清单与校验值](docs/m3/release.md) |
| M3 菜单、保存与桌面流程怎么复测 | [M3 集成测试用例表](tests/cases-integration.md) · [功能截图](docs/m3/images/) · [菜单回归脚本](tests/test_console_menu.py) |
| 谁负责哪个模块，各阶段要交什么 | [五人初步分工](#五人初步分工) · [开发里程碑](#开发里程碑) · [分工与贡献](docs/contributions.md) · [开发日志](docs/dev-log.md) |

## 场景与功能

系统面向校内学生社团，管理投影仪、无线麦克风、三脚架等共用器材。每件器材都有唯一编号。

- **器材台账**：按编号或名称查询，支持新增、删除、修改和排序，按类别统计在库和借出数量。
- **借出与归还**：借出时记录借用人代号、借出日期和应还日期。归还后释放器材并保留历史记录。遇到重复借出、重复归还或删除借出中的器材时，给出具体提示。
- **逾期与历史查询**：选择查询日期，查看应还日期早于该日且仍未归还的器材。到期当天仍算借出中。按器材编号查看历次借还记录。
- **加载与保存**：启动后由用户选择数据文件。支持保存修改并在重启后恢复台账和借还历史。

备选题目为课程作业管理和校园失物招领登记。

## 桌面界面（C++ / Win32）

M1 曾拟用 Qt Widgets。M3 交付环境只有 MinGW g++ 与 Windows SDK，没有 Qt 工具链，因此采用系统自带的 **Win32 Common Controls** 实现原生 Windows 桌面窗口，不需要额外运行库。控制台入口保留，桌面和控制台共用同一个 [C++17 公共接口](include/equipment/project_api.hpp) 与五个核心模块。

- **主窗口**：中央台账列表显示编号、名称、类别、状态和应还日期；顶部有编号/名称搜索框、状态下拉筛选（全部/在库/借出中/已逾期）、查询日期及打开/保存按钮。
- **样式**：浅色背景和对齐表头；绿色表示在库，蓝色表示借出中，红色表示已逾期，同时保留状态文字。状态列只根据业务层返回的状态着色。
- **菜单与操作**：通过“文件、器材、借还、统计”菜单、工具条按钮与快捷键访问功能；按钮按所选行状态启用，新增、编辑、借出、归还、设置日期使用表单，历史与统计用只读表格弹窗。
- **结果提示**：底部状态栏显示加载、操作、保存成功/失败或未保存提示；非法日期、重复编号、重复借还、删除有历史器材等均有中文消息框。标题末尾的 `*` 表示有未保存修改。

实际运行界面见 [M3 功能截图](docs/m3/images/)，模块、校验与集成细节见 [M3 桌面集成与个人归档说明](docs/m3/desktop-integration.md)。

## 实现、运行与样例数据

器材和借用记录分别用结构体与指针实现手写单链表。文件读写使用 C++ 文件流按行校验或输出，加载先写临时链表，保存先写同目录 `.tmp` 临时文件再替换目标。控制台先验证查询、增删改、借还和保存，Win32 桌面版再把窗口与表单接到同一套 C++ 函数。

使用一个文本文件的两个区段保存器材与借用记录。样例数据覆盖在库、借出未到期、已逾期和已归还四种情况，借用人采用虚构代号。

最终交付 Windows 可执行程序、样例、报告和源码。控制台与桌面版均可从本仓库构建；发布二进制静态链接，只依赖 Windows 系统 DLL。

## 编译与运行（控制台版）

需要 C++17 编译器（MinGW g++ 或 MSVC）。用 CMake：

```bash
cmake -S . -B build
cmake --build build --config Release
build/equipment_loan.exe            # 选菜单 1 后回车加载 data/sample-v1.txt
build/equipment_loan.exe 其他数据文件.txt
```

Visual Studio 等多配置生成器会把可执行文件放在 `build/Release/` 下，此时使用 `build\Release\equipment_loan.exe` 运行。

不用 CMake 时，在仓库根目录执行：

```bash
g++ -std=c++17 -Iinclude src/common.cpp src/inventory.cpp src/storage.cpp src/loans.cpp src/reports.cpp src/main.cpp -o build/equipment_loan.exe
```

请先加载文件再编辑。菜单 12 只写回最近一次成功加载的文件。加载失败时原数据和保存路径保持不变，尚未成功加载时禁止保存。演示前建议复制样例，使用副本操作。

启动后按菜单序号操作：1 加载数据、2 查看台账、3~5 增改删、6 借出、7 归还、8 历史、9 排序、10 分类统计、11 设置查询日期、12 保存、0 退出。

### 桌面版（Windows，MinGW g++）

在仓库根目录、已把 MinGW 的 `bin` 加入 `PATH` 的终端中执行（PowerShell 续行符为反引号）：

```powershell
New-Item -ItemType Directory -Force build | Out-Null
windres -I src src/gui.rc -O coff -o build/gui_res.o
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -DUNICODE -D_UNICODE -Iinclude `
  src/common.cpp src/inventory.cpp src/storage.cpp src/loans.cpp src/reports.cpp src/gui_main.cpp `
  build/gui_res.o -mwindows -municode -o build/equipment_loan_gui.exe `
  -lcomctl32 -lcomdlg32 -lshell32 -lole32 -luuid -lgdi32
build\equipment_loan_gui.exe
```

也可以用 CMake：Windows 下配置后会同时生成 `equipment_loan_gui` 目标，多配置生成器位于 `build/Release/`。桌面版可直接双击或传一个数据文件路径作为第一个参数；无参数时依次尝试可执行文件旁 `data/sample-v1.txt`、上一级目录的 `data/sample-v1.txt`、当前目录的 `data/sample-v1.txt`。演示前请先把样例复制到临时目录并用“打开数据”选择副本，避免编辑原件。

### 自动化回归

五组 C++ 测试（仓库根目录）：

```bash
bash tests/run-tests.sh        # 或 Windows cmd： tests\run-tests.bat
```

构建控制台版后，再运行保存路径、存储和菜单集成 Python 回归（`python tests/test_save_path.py build/equipment_loan.exe -v` 等）：

```powershell
python tests/test_save_path.py build/equipment_loan.exe -v
python tests/test_storage_load.py build/equipment_loan.exe -v
python tests/test_storage_save.py build/equipment_loan.exe -v
python tests/test_console_menu.py build/equipment_loan.exe -v
```

当前结果：C++ 借还 86、台账 42、存储 30、统计 45、全流程 28，共 **231 项断言通过**；Python 四组 3+4+4+4=15 个用例中 14 个通过，存储保存组保留 1 个已有预期失败（固定暂存名问题，由 @rstqxq 回归复现，未改其模块）；新增菜单集成 4 个用例全部通过。桌面版隔离副本实际流程 **56 个检查点通过**。逐项步骤、预期和截图索引见 [M3 集成测试用例表](tests/cases-integration.md)。

## 五人初步分工

| 成员 | 开发模块 | 测试与文档 |
| --- | --- | --- |
| @xiaoxiongx0805-lgtm | 主窗口与菜单、输入校验、模块集成 | 功能模块图、编译运行说明、完整流程演示 |
| @XieShuLeaf | 器材单链表、编号查重、器材增删改查 | 数据结构说明；测试空链表、重复编号和删除首尾节点；补充测试用例表、开发日志；修复 MSVC 构建并参与可执行程序打包 |
| @rstqxq | 文件加载与保存、坏数据提示 | 文件格式与样例数据，测试文件不存在、格式错误和保存后重新加载 |
| @ElementaryEunectes | 借用记录单链表、借出、归还和历史查询 | 借还状态说明，测试重复借出、重复归还和删除借出中的器材 |
| @una-DmeuY | 排序、分类统计和逾期筛选 | 排序算法说明，测试相同排序值、空结果和到期当天 |

每人负责自己模块的代码、测试和报告小节。M1 先一起确定数据字段、文件格式与函数接口，随后并行开发。

M3 收尾由 @xiaoxiongx0805-lgtm 负责 Win32 主窗口、菜单与输入校验、模块集成、全量回归、报告与打包；最终实际分工和每人的提交记录见 [分工与贡献](docs/contributions.md)。

## 开发里程碑

| 阶段 | 阶段成果 | 建议标签 |
| --- | --- | --- |
| M1 设计阶段 | 确定场景、分工、功能模块图、文件格式和样例数据 | `m1-design` |
| M2 基础实现阶段 | 完成手写单链表、文件加载与保存、查询和增删改，验证保存后能重新加载 | `m2-core` |
| M3 完整实现阶段 | 接通桌面界面、借还、历史查询、排序、统计和逾期筛选，提交测试用例、调试记录和设计报告 | `m3-final` |

完成每阶段的实际成果后，在对应的 Git 提交上打标签。每人至少在 3 个不同日期完成 6 次有意义的提交，提交说明写清改动内容和原因。开发日志随进度记录设计选择、失败尝试和修改原因。

@xiaoxiongx0805-lgtm 的 M3 分工已于 2026-12-28 完成：Win32 桌面主窗口、菜单与输入校验、模块集成、231 项 C++ 断言复测、新增菜单回归 4 项、桌面流程 56 个检查点、按课程模板整理的 [设计报告 PDF](docs/m3/report.pdf) 与个人归档文件均已整理。**目前仅是本人 M3 进度归档，其他组员尚未全部完成任务，暂不打 `m3-final` 标签；待全组完成并确认后再由小组统一打标。** 个人归档材料与校验值见 [个人归档清单](docs/m3/release.md)。

验收演示可按以下顺序进行：加载样例数据、借出投影仪、按查询日期查看逾期记录、归还投影仪、保存并重启程序、查看已归还的历史记录。

## 课程提交要求

- 仓库内提交源码、样例数据、README、测试用例表、开发日志和小组分工与贡献表。
- 核心单链表操作和文件读写由组员手写。报告记录至少 5 个真实调试问题及解决过程，并说明 AI 的用途和修改情况。
- 每位组员准备个人讲解视频，介绍自己负责的关键函数、边界条件和调试问题。
- 在超星提交仓库链接、最终提交哈希或标签、设计报告 PDF、源码压缩包、可执行程序、编译运行说明和样例数据。若届时仓库是私有的，提交前确认教师账号能访问。
