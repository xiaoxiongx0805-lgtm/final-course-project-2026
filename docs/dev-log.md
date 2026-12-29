# 开发日志

## 2026-12-29 主窗口、控制台与集成测试（组长负责范围）

- **基线与范围。** 本地从 `593ca2e` 快进至 `c56685e`，同步 @rstqxq 的[存储测试记录](../tests/cases-storage.md)。本轮仅改两个入口、桌面清单、菜单测试及相关文档，未改四位组员负责的业务实现。
- **窗口缩小时的布局。** 原布局分别从左右定位日期与文件按钮，两端在 1120 逻辑像素宽时已发生重叠。保留 980 的最小宽度，空间不足时把文件操作移到下一行，七个操作按钮按可用宽度排列。末列也随窗口缩小。清单改为系统 DPI 感知，与启动时一次读取 DPI 的实现一致。测量数据见[调试记录 D06、D07](m3/debug-cases.md)。
- **如何保护未保存的记录。** 若先要求确认再读文件，输入错误路径也会触发放弃提示。因此先读入临时数据，读取失败直接返回。仅在新文件有效且原数据已修改时询问，明确输入 Y 才切换。取消时释放临时链表，确认时交换两个头指针并释放旧链表。保存失败保留提示。菜单 0 同样确认，输入流结束时仍退出，程序不会自动保存。
- **输入校验。** 旧版允许在没有有效文件时新增，之后无法保存。现要求先加载再修改或排序。筛选菜单删除对 0 的特殊放行，空行仍默认全部。窗口、清单和控制台统一使用完整项目名。
- **构建与复测。** Windows、MinGW g++ 16.2.0、C++17。首次按中文绝对路径链接目标文件失败，改用相对路径后成功。另用 -O2 -static 分别构建两个入口并重跑 Python 用例。五组 C++ 共 231 项断言通过。菜单旧版 4/9，新版 9/9。路径 3/3、加载 4/4、保存 3/4，合计 19/20，余下 1 项为同名暂存文件冲突。桌面本轮仅测布局，12 月 28 日的 56 个检查点未全量重跑。
- **AI 辅助。** 组长提出范围与交付要求，Codex 辅助定位问题、修改界面与控制台、编写回归用例、运行对照测试并起草[桌面开发说明](m3/desktop-development.md)与日志。上述改动待组员复核，不计作已提交的个人成果。

## 2026-12-28 @xiaoxiongx0805-lgtm M3 主窗口、菜单校验与模块集成

- **桌面入口落地。** M1 拟用的 Qt Widgets 在本机没有工具链，M3 改用 Windows 自带 Win32 Common Controls，新增 [gui_main.cpp](../src/gui_main.cpp)、[gui.manifest](../src/gui.manifest) 与 [gui.rc](../src/gui.rc)，CMake 增加 Windows 桌面目标并复用同一组核心源文件。界面提供搜索、状态筛选、查询日期、按状态着色的只读台账、按选中行启用的增改删/借还按钮、历史与统计只读弹窗、菜单快捷键、状态栏和未保存星号。所有写操作先校验再调用既有公共 API，失败弹中文原因并保留输入和链表；提交 `2dbc0dde`。
- **菜单输入校验。** 顶层菜单空回车原先被 `promptChoice` 当成 0 而退出。改为显式 `emptyValue` 参数：默认空串为无效，只有筛选菜单传 1 表示全部；EOF 仍正常停止。新增 [test_console_menu.py](../tests/test_console_menu.py) 覆盖空行/非数字/超长数字、非法筛选、非法日期、空格规范化、增改删、重复借还、到期边界、历史不覆盖、排序统计和保存重载（4 个用例 OK）。提交 `1867da69`。
- **Win32 集成调试。** 1) 资源脚本把清单类型写成符号 `RT_MANIFEST`，windres 生成成了字符串资源名，Common Controls v6 未启用；改数字类型 `1 24 "gui.manifest"` 后主题和表头正常。2) 通用模态表单初始标题空白，在 `WM_CREATE` 显式 `SetWindowTextW` 后正常。3) 状态列需设置 `clrText` 才稳定着色，绿/蓝/红与文字并存。4) 排序、日期切换和保存刷新后按编号恢复选中行，按钮状态随选中/状态更新。
- **复测结果。** Windows + MinGW g++ 16.2.0 C++17 重新编译控制台、桌面版与五组 C++ 测试并全部通过：借还 86、台账 42、存储 30、统计 45、全流程 28，共 231 项断言。原有 Python 保存回归保持原状：`test_save_path` 3 项 OK、`test_storage_load` 4 项 OK、`test_storage_save` 3 项通过加 1 项预期的已知暂存名冲突失败；新增菜单回归 4 项 OK。桌面自测在隔离样例副本上经三次进程启动完成 56 个检查点，覆盖编辑空名称、重复编号、非法日期、日期倒序、借出/归还、保存重启、逾期、历史、统计、名称降序、搜索、逾期筛选、删除无历史器材、拒绝删除有历史器材及未保存退出确认；截图见 [docs/m3/images](m3/images/)，步骤见 [M3 集成测试用例表](../tests/cases-integration.md)。


## 2026-12-28 @ElementaryEunectes 借还设计稿与历史核对

- 补 [借还模块设计](m1/system-design/ElementaryEunectes.md)：状态由 `returnedOn` 是否为空推导；借出按“字段 → 日期先后 → 器材存在 → 未归还记录”的顺序校验；归还只写当前未归还记录的 `returnedOn`；历史按 `loanHead` 顺序复制，校验失败不动 `rows`。
- [test_flow.cpp](../tests/test_flow.cpp) 在保存重载之后补“核对历史”的断言：已归还的 A01 再次归还返回 `NotBorrowed` 且原 `returnedOn` 保持 2026-12-06；再次借出并归还后历史两条，顺序为 U01（12-01 借、12-06 还）、U07（12-07 借、12-09 还）；再次保存重载，两条记录都还在。流程测试从 19 项增至 28 项。
- [cases-loans.md](../tests/cases-loans.md) 的断言数由 79 改为 86（第 8 组“编号边界与历史副本”漏记），删掉对仓库里已不存在的 `tests/test_loans_run.txt` 的引用，修正 L-09、L-10 里竖线转义多写的一个反斜杠。

## 2026-12-27 @una-DmeuY 查询、排序与统计测试补充

- 扩充 [test_reports.cpp](../tests/test_reports.cpp)：补充空链表/单节点排序、同名器材升序/降序稳定性、空器材链表分类统计，以及同一器材“已归还 + 未归还”两条借用记录并存时的状态判定和排序后逾期列表顺序。测试从 36 项增至 45 项，MSVC C++17 下输出 `通过 45 项，失败 0 项`。
- 新增 [测试用例表](../tests/cases-reports.md)，按 8 组用例记录查询、关键字匹配、错误输出保留、排序稳定性、分类统计、到期当天/次日与多条借用记录；README 文件导航补充本模块入口。
- 相关提交 `3c2325f`（测试）、`299e657`（用例表与设计稿）。

## 2026-12-27  @xiaoxiongx0805-lgtm M2 控制台保存路径修复与 M2 归档
- 复现：打开有效文件后，菜单 1 加载不存在的文件，再用菜单 12 保存。旧版保留了原台账，却在错误路径创建了文件。若加载的是格式错误的已有文件，保存还会覆盖该文件。
- 原因与修改：控制台在调用 `loadData` 前就改写了 `dataPath`。现在启动参数和菜单输入都只在读取成功后成为保存目标。首次加载成功前，菜单 12 提示先加载文件。
- 在临时目录运行 [保存路径回归测试](../tests/test_save_path.py)，命令为 `python tests/test_save_path.py build/equipment_loan.exe`。原版 3 项中 2 项失败，修复后 3 项全通过，覆盖失败后保留旧路径、没有有效路径时拒绝写入、成功切换后写回新文件。
- 使用 Windows g++ C++17 复测原有五组测试，借还 86 项、台账 42 项、存储 30 项、统计 36 项、流程 19 项全部通过。
- 将 [`m2-core`](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/releases/tag/m2-core) 标在了 12 月 27 日的 `3006941`。该版本包括手写单链表、文件加载与保存、查询和增删改，验证保存后能重新加载。

## 2026-12-26 器材台账文档归档

- 完善器材台账模块的文档入口：README 文件导航新增 M1 设计稿、M2 数据结构说明和台账测试用例表链接，贡献表登记 @XieShuLeaf 已完成的构建修复、测试和设计文档。
- 设计稿记录单链表结构、编号查重、增删改流程、借用历史限制和测试映射；数据结构说明记录结点、函数行为、复杂度和边界情况。台账单元测试现为 6 组 42 项，五组测试合计 213 项通过。

## 2026-12-25 @xiaoxiongx0805-lgtm M1 归档与 M2 控制台复测

- 将 [`m1-design`](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/tree/m1-design) 标在 12 月 23 日的 `7e47f8d`。该版本包含场景说明、五人分工、功能模块图、数据格式和样例。后续补充的个人设计稿见[当前设计目录](m1/system-design/)。
- Codex 在 Windows 临时目录中解压 `e6dd158` 的源码，使用 g++ 16.2.0 和 C++17 运行 [tests/run-tests.bat](../tests/run-tests.bat)。借还、台账、存储、统计、完整流程五组均通过，其中台账 42 项、统计 36 项、完整流程 19 项。
- 流程测试确认 A01 在应还日当天仍为借出中，次日进入逾期列表。归还并保存重载后，A01 恢复在库，借用历史仍可查询，A04 的原有历史也保留。
- 本轮只验证自动化测试。下一步按[分工建议](contributions.md#下一步分工建议)在控制台手动走一遍菜单，核对输入提示、增删改查和重启后的数据。
## 2026-12-24 至 25 日 @XieShuLeaf 编译修复与台账测试

- **中文源码编译失败。** 据 `9087861` 的提交记录，MSVC 按系统默认代码页读取 UTF-8 源码时出现 C4819 警告，部分中文内容导致编译失败。在 [CMakeLists.txt](../CMakeLists.txt) 中为主程序和五个测试目标统一添加 `/utf-8`。该提交记录的 Release 构建成功，扩充台账用例前的五组测试共 201 项通过。
- **补测删除与输入边界。** `afe4616` 扩充[台账测试](../tests/test_inventory.cpp)，覆盖空链表、删除唯一结点、16 位编号和空类别。器材即使已经归还，只要存在借用历史，删除仍应返回 `HasLoanHistory`。无历史记录的器材可正常删除。
- **整理复测依据。** `e6dd158` 补充[台账测试用例表](../tests/cases-inventory.md)，按 I-01 至 I-23 列出前置条件、操作、预期结果和实测结果。

## 2026-12-23 @una-DmeuY 排序、分类统计与逾期筛选 M1 设计

- 新增 [排序、分类统计与逾期筛选模块设计](m1/system-design/una-dmeuY.md)，记录 `queryEquipment`、`sortEquipment`、`countByCategory` 的数据与状态约定、排序算法、逾期筛选边界和测试映射；公共接口以 [project_api.hpp](../include/equipment/project_api.hpp) 为准。
- 状态不由 `Equipment` 保存，而是由“该器材 `returnedOn` 为空的借用记录 + 查询日期”推导：无未归还记录为在库，`dueOn < asOf` 为已逾期，`dueOn == asOf` 仍为借出中。`Borrowed` 与 `Overdue` 筛选互斥，逾期筛选复用 `queryEquipment(..., StatusFilter::Overdue, asOf, ...)`。
- 排序采用单链表归并排序，只重接 `next` 指针，关键字相等时取左段以保持稳定；分类统计用 `std::map` 让类别按字符串升序，`available`、`borrowed`、`overdue` 三列互斥。
- 对照 [test_reports.cpp](../tests/test_reports.cpp) 的查询、排序、统计三组用例，确认“相同排序值、空结果、到期当天”均有断言；在 MSVC C++17 下运行 `test_reports` 通过 36 项。
- 相关提交 `3a0b867`（设计稿）；贡献表已更新。

## 2026-12-23 @xiaoxiongx0805-lgtm 控制台基线复查

- 核对借还模块 [PR #1](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/pull/1)。PR 已关闭，其提交 `19b4108` 与 `main` 上的 `b14257d` 补丁一致。当前控制台基线为 `cbbdbb8`。
- 在 Windows 上用 `g++` 按 C++17 编译控制台程序，并运行 [Windows 测试脚本](../tests/run-tests.bat)。借还、台账、存储、统计和完整流程五组测试全部通过。完整流程组 19 项通过，覆盖加载样例、借出、逾期边界、归还、保存重载和历史查询。
- 总体设计移到 [xiaoxiongxiong.md](m1/system-design/xiaoxiongxiong.md)，README、数据与接口约定和流程测试注释中的路径同步更新。相关提交 `745d373`、`ab22507`。
- 当前可复测的版本为控制台版。Qt 界面集成与 Windows 发布包仍待完成。

## 2026-12-23 @ElementaryEunectes 其余模块控制台版

其余模块暂未有人提交，按同一份 project_api.hpp 补了 reference 实现，接口原样不动。

- inventory.cpp：新增校验编号、名称、类别后尾插，编号查重返回 DuplicateId；修改只动名称与类别；删除先看有没有借用记录（HasLoanHistory），摘链分删头和删中间/尾。
- storage.cpp：版本行、区段顺序、字段数、字段值、编号重复、借用引用不存在器材、同一器材多条未归还都按行号报 InvalidFileFormat，缺区段报末行下一行；先读入临时 ProjectData，全部通过才替换当前数据。保存写同目录 .tmp，成功后用 MoveFileExW 替换目标文件。
- reports.cpp：状态统一由未归还记录和 asOf 推导，dueOn == asOf 仍是借出中；关键字匹配编号或名称，区分大小写；排序用单链表归并排序，键相等取左段保持稳定；分类统计三列互斥、类别升序。
- main.cpp：控制台菜单。命令解析原来只认一位数字，菜单 11 选不进去，改成最多三位数字后正常；输入统一去首尾空格和 Tab 再交给业务函数。
- 新增 internal.hpp 放共用的校验与查找，loans.cpp 改成调用它。新增 test_inventory、test_storage、test_reports、test_flow，tests/run-tests.sh 一次跑完，合计 201 项断言通过。

## 2026-12-22 @ElementaryEunectes 借还模块

按 `docs/m1/data-and-api.md` 与 `include/equipment/project_api.hpp` 实现 `src/loans.cpp`。

**状态判定。** `Loan` 没有状态字段，是否借出中只能由未归还记录推导：`equipmentId` 相同且 `returnedOn` 为空。借出前的查重、归还时的定位都要遍历 `loanHead` 找到这条记录，不能只看器材本身。同一器材最多一条未归还记录，这个约束不写进结构体，靠 `borrowEquipment`、`returnEquipment` 和加载时的校验共同维持。

**归还。** `returnEquipment` 查找 `returnedOn` 为空的记录并填写归还日期；找不到时返回 `NotBorrowed`。接口的 `Error` 枚举没有单独的“重复归还”，考虑过归入 `AlreadyBorrowed`，但那是借出方向的错误码，语义不对，最后与“从未借出”统一为 `NotBorrowed`，界面需要区分时可以先用 `getLoanHistory` 看有没有记录。这里容易写错的是“取该器材最后一条记录并写入归还日期”：第一次归还后记录已经有 `returnedOn`，第二次调用仍会命中同一条并覆盖原归还日期，历史就被改坏了。按 `returnedOn` 为空查找才能保证重复归还不会改动已有记录。

**校验顺序。** 借出依次校验编号格式、借用人代号、日期格式与先后，再查器材是否存在、是否已有未归还记录。编号格式合法但查不到返回 `EquipmentNotFound`，格式不对返回 `InvalidField`；应还早于借出、归还早于借出都返回 `InvalidDate`。日期直接按字符串比较，前提是 `isValidDate` 已保证定长补零格式，否则（例如 `2026-2-3` 这种未补零的输入）比较结果不可靠，所以日期格式校验必须在先后比较之前。

**历史查询。** 文档要求参数校验失败时保留调用方原有的 `rows`，因此 `rows.clear()` 只能放在编号与器材校验之后；写在函数开头的话，器材不存在时输出向量就被清空了。返回顺序按 `loanHead` 的遍历顺序，不按日期重排。

**公共函数。** `isValidDate`、`clear` 在头文件里属于公共操作，目录规划没有指定文件，暂放 `src/common.cpp`。如果组长已在其他文件实现，删除 `src/common.cpp` 并调整编译列表即可。

**测试。** `tests/test_loans.cpp` 共 25 条用例、79 项断言，覆盖日期边界（2024/2000/2023/1900 年的 2 月 29 日、0000 年、未补零月份）、同日借还、重复借出与重复归还、归还后再借、历史顺序，以及校验失败时 `rows` 保持不变。`tests/run-tests.sh` 一条命令完成编译和运行。
