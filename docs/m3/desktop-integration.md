# M3 桌面集成与个人进度归档说明

本文对应 @xiaoxiongx0805-lgtm 的 M3 分工：主窗口与菜单、输入校验、模块集成。实现入口是 [src/gui_main.cpp](../../src/gui_main.cpp)，所有业务规则仍由 [project_api.hpp](../../include/equipment/project_api.hpp) 后面的模块负责，窗口层不直接改写链表结点。本次只改本人负责的 `src/gui_main.cpp`、资源文件和 `src/main.cpp` 的菜单输入，并新增自己的测试与文档；未修改其他组员的业务模块、测试与贡献记录。**目前其他组员尚未全部完成任务，本文件是个人进度归档，暂不打 `m3-final` 标签。** 个人归档清单与校验值见 [release.md](release.md)，按课程模板整理的设计报告见 [report.pdf](report.pdf)。

## 1. 实现选择

M1 曾拟用 Qt Widgets。M3 落地时选用 Windows 自带的 Win32 Common Controls 实现桌面窗口：环境只有 MinGW g++ 16.2.0 与 Windows SDK，没有 Qt；原生控件不需要额外运行库，能直接生成独立的 `equipment_loan_gui.exe`，并把工作重点放在界面与既有 C++ 模块的真实集成上。控制台入口 `equipment_loan.exe` 保留，两者共用同一组 `.cpp` 业务模块和同一个数据文件格式。

课程说明允许键盘交互并要求给出操作提示，图形界面属于可选加分项。桌面版提供可见窗口、搜索筛选、按状态启用的按钮、表单校验、错误提示、历史与统计的只读列表窗口；底层仍是手写单链表与文件读写。

## 2. 主窗口与操作入口

| 区域 | 实现 |
| --- | --- |
| 顶部工具条 | “搜索台账”输入框、状态下拉框（全部状态 / 在库 / 借出中 / 已逾期）、“查询”、“设置查询日期”、查询日期显示、“打开数据”、“保存数据” |
| 台账列表 | 只读 ListView：编号、名称、类别、状态、应还日期；`在库` 用绿色、`借出中` 用蓝色、`已逾期` 用红色，同时保留状态文字 |
| 操作按钮 | 新增器材、编辑器材、删除器材、借出登记、归还登记、借用历史、分类统计 |
| 菜单栏 | 文件（打开、保存、退出）、器材（新增、修改、删除、刷新）、借还（借出、归还、历史）、统计（六种排序、分类统计、设置查询日期） |
| 状态栏 | 显示加载成功、共多少件、操作结果、保存结果或“未保存”提示 |
| 窗口标题 | 显示数据文件名；有未保存的内容时在末尾显示 `*` |

按钮随所选行启用：没有选中行时，编辑、删除、借出、归还、历史均禁用；选中在库器材时只启用“借出登记”，选中借出中或已逾期的器材时只启用“归还登记”。载入数据前编辑类按钮禁用，“打开数据”可用。菜单命令仍会再次检查前置状态，给出提示，而不是依赖按钮的禁用状态。

查询关键字对编号或名称做子串匹配，区分大小写；状态筛选叠加在关键字上。`设置查询日期` 只改变查看状态，不修改台账；修改后重新查询。新增、修改、删除、借还、排序、保存均通过核心函数完成，成功后刷新列表并保留同一器材的选中状态。

## 3. 输入校验与错误处理

界面输入先去掉首尾空格与 Tab，再交给业务层；`Error` 枚举在 [errorMessage](../../src/gui_main.cpp) 中统一转成中文提示。校验失败时保留当前链表和界面数据，表单会带着刚才的输入重新打开，便于修改。

| 操作 | 界面与业务校验 | 成功后的动作 |
| --- | --- | --- |
| 新增器材 | 新增表单三字段；业务层校验编号格式、必填、禁用字符、编号唯一 | 写入链表尾部，刷新并选中新器材 |
| 编辑器材 | 编号只读；可改名称、类别；业务层校验字段与目标存在 | 只更新名称和类别，保留原编号 |
| 删除器材 | 确认框显示编号和名称；业务层拒绝删除有任何借用历史的器材 | 摘链并释放结点，刷新列表 |
| 借出登记 | 仅对在库器材开放；借用人必填；借出、应还日期按 `YYYY-MM-DD` 校验且应还不早于借出；业务层检查已借出 | 追加未归还记录，更新状态和应还日期提示 |
| 归还登记 | 仅对借出中或已逾期开放；归还日期格式与先后顺序交给 `returnEquipment`；业务层无未归还记录时拒绝 | 填写该条未归还记录的归还日期，器材恢复在库 |
| 设置查询日期 | 先用公共 `isValidDate` 校验，再更新界面日期 | 重新查询；不把查看状态记为数据修改 |
| 借用历史 | 调用 `getLoanHistory`；无历史时提示“暂无借用记录” | 弹出只读表格：借用人、借出日期、应还日期、归还日期 |
| 分类统计 | 按当前查询日期调用 `countByCategory` | 只读表格列出各类别在库、借出中、已逾期、合计及总计 |
| 排序 | 按编号、名称或类别升序/降序调用 `sortEquipment` | 刷新当前筛选结果并保留选中器材；排序结果随保存写入文件 |

更换数据文件前若有未保存修改，会先确认；退出时也一样。打开或加载失败时保留当前链表、当前文件名与未保存状态，错误框给出失败原因，格式错误包含行号。

## 4. 文件加载、保存与界面刷新

- 启动时若命令行传入数据文件路径则尝试加载；没有参数时依次寻找可执行文件旁 `data/sample-v1.txt`、上一级目录的 `data/sample-v1.txt` 和当前目录的 `data/sample-v1.txt`。找不到样例时显示空窗口，可用“打开数据”继续。
- “打开数据”使用系统文件选择对话框，只调用 `loadData`。加载成功能才替换内存两条链表并切换保存目标；失败则保留旧数据和旧保存路径。
- “保存数据”只写回最近一次成功加载的文件，调用既有 `saveData`。保存成功后清除文件名的未保存星号并刷新状态栏；失败保留目标与界面当前数据，错误原因由存储模块返回。
- 所有写操作失败都发生在修改核心数据之前；界面的 `dirty` 标记只在内存链表成功改变后设置。筛选、搜索、日期切换不算未保存修改。

## 5. 代码组织

| 文件 | 职责 |
| --- | --- |
| [src/gui_main.cpp](../../src/gui_main.cpp) | `MainWindow` 主窗口、菜单/快捷键、工具条、列表刷新、按钮状态、纯 Win32 的通用表单与只读列表窗口、UTF-8/UTF-16 转换、中文错误文本 |
| [src/gui.rc](../../src/gui.rc)、[src/gui.manifest](../../src/gui.manifest) | 数字资源类型 24 嵌入清单：启用 Common Controls v6 视觉样式与 PerMonitorV2 DPI 声明 |
| [CMakeLists.txt](../../CMakeLists.txt) | 原控制台目标不变；Windows 下新增 `equipment_loan_gui`，复用 `CORE_LIB_SOURCES`，链接 `comctl32 comdlg32 shell32 ole32 uuid gdi32` |
| [src/main.cpp](../../src/main.cpp) | 控制台菜单解释：直接回车在顶层菜单计为无效，筛选菜单的空回车显式表示“全部” |
| [src/storage.cpp](../../src/storage.cpp)、[tests/test_storage_save.py](../../tests/test_storage_save.py) | 其他组员负责的文件存取模块及测试；桌面版只通过公共 API 调用，本次 M3 未修改。固定 `.tmp` 暂存名覆盖外部文件的复现仍作为已知预期失败保留 |

桌面版是单线程消息循环；模态表单和只读窗口在各自的小消息循环里处理 Tab、Enter、Esc 与关闭。界面只使用 `EquipmentRow`、`Loan`、`CategoryCount` 等副本显示数据，真正的器材与借用记录仍是 `ProjectData` 的两个手写单链表。

## 6. 构建与运行（Windows / MinGW g++）

在仓库根目录、同一 MinGW 终端中执行：

```powershell
New-Item -ItemType Directory -Force build | Out-Null
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude `
  src/common.cpp src/inventory.cpp src/storage.cpp src/loans.cpp src/reports.cpp src/main.cpp `
  -o build/equipment_loan.exe
windres -I src src/gui.rc -O coff -o build/gui_res.o
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -DUNICODE -D_UNICODE -Iinclude `
  src/common.cpp src/inventory.cpp src/storage.cpp src/loans.cpp src/reports.cpp src/gui_main.cpp `
  build/gui_res.o -mwindows -municode `
  -o build/equipment_loan_gui.exe -lcomctl32 -lcomdlg32 -lshell32 -lole32 -luuid -lgdi32
```

也可使用 CMake：`cmake -S . -B build`，构建后运行 `build/equipment_loan_gui.exe`（多配置生成器在 `build/Release/`）。桌面版可直接双击；默认会加载样例副本，演示前建议先把 `data/sample-v1.txt` 复制到临时目录，再通过“打开数据”或启动参数指向副本，避免演示修改原始样例。控制台版菜单与命令保持原 README 中的用法。

## 7. 验证摘要

- Windows g++ 16.2.0 C++17 重新编译控制台、桌面版与五组 C++ 测试：借还 86、台账 42、存储 30、统计 45、全流程 28，共 **231 项断言通过**。
- Python 原有三组保存回归与新增菜单回归：`test_save_path` 3 项 OK、`test_storage_load` 4 项 OK、`test_storage_save` 结果为 OK（3 项通过、1 项 `expected failures=1`，即已由存储负责人复现的固定暂存名冲突，本次未越权修复）、`test_console_menu` 4 项 OK；合计 15 个用例方法中 14 个通过、1 个保留为预期失败。
- 桌面版在隔离的 `guitest` 副本上用 Win32 消息驱动自测，跨三次启动完成 56 个检查点：载入、行选择与按钮状态、非法日期/空名称/重复编号/日期倒序/删除有历史器材拦截、新增、编辑、借出、保存重启、逾期判断、归还、历史、统计、按名称降序、搜索、逾期筛选、删除确认、未保存退出确认。截图由窗口渲染捕获，保存于 [docs/m3/images](images/)。
- 测试用例与逐步结果见 [tests/cases-integration.md](../../tests/cases-integration.md)；测试脚本见 [tests/test_console_menu.py](../../tests/test_console_menu.py)、[tests/test_storage_save.py](../../tests/test_storage_save.py) 等。
