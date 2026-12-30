# 全员开发日志

按 Git 作者时间（北京时间）倒序排列。新记录放在下方第一条之前，同日沿用日期标题。四条 Codex 署名提交单列于文末。

## 2026-12-30

### 组长组织 M3 验收 · xiaoxiongx0805-lgtm

从下方修复提交导出干净源码，在独立目录用 CMake、Ninja 和 MinGW 重新构建。CTest 的 10 组测试全部通过。另用仓库外的控制台 EXE 运行 25 个 Python 用例，打开桌面 EXE 核对样例与分类统计。详见[验收记录](m3/acceptance.md)。

### 16:15:00 · xiaoxiongx0805-lgtm · [b14605a](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/b14605a4b5b377c87f33caffcb0c1c44f49f2c83)

修复保存同名文件冲突、关闭错误漏检和字符校验，补充中文路径及窗口回归。

旧版会截断已有的 A.txt.tmp。改为在目标文件旁独占创建暂存目录，遇到已占用的名称就跳过。写入、刷新并关闭后才检查流状态，失败时不替换原件。旧测试用预建同名目录模拟失败，修复后该目录应受到保护，因此改用占满 64 个候选位置触发失败。另在一次性副本中模拟关闭后流出错，核对原件、暂存清理和未保存提醒。

补充 UTF-8 解码与 C1 控制字符检查，控制台使用宽字符命令行和 UTF-8 路径。主窗口初始尺寸参考桌面工作区。新增隐藏窗口测试，检查两组 DPI 参数下的控件边界、相交情况、加载和搜索。组长指定修复范围，Codex 辅助修改了存储、字段校验、入口代码、测试及构建配置。

## 2026-12-29

### 20:58:36 · ElementaryEunectes · [bcb77d3](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/bcb77d3bd7b803cbffca69b8e6f1a57ca35759a9)

补充 [M2 借还数据结构与接口说明](m2/loans-history.md)：Loan/LoanNode 结构、三个函数流程与错误码、状态判定、复杂度、测试覆盖；并回应 P2-03：数据格式只要求同一器材最多一条未归还记录，已归还记录的历史借期允许重叠（前一条应还日期较晚但提前归还后又借出是正常的补录路径）。`borrowEquipment` 只查未归还记录，加载只拒绝两条未归还记录；若以后要禁止重叠，需要在 storage 加载校验收紧并同步 `data-and-api.md`。

### 19:57:43 · ElementaryEunectes · [b303c9e](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/b303c9e9c64f1885ddb73346e1bf8e7d9dda96fa)

[tests/test_loans.cpp](../tests/test_loans.cpp) 新增第 9 组（多器材交替借还、重复归还后原归还日期不变、历史顺序）与第 10 组（借期重叠），断言 86→104；[cases-loans.md](../tests/cases-loans.md) 补 L-27、L-28，M1 设计稿测试映射同步。


### 17:12:38 · rstqxq · [6162e57](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/6162e5759e6ff9622282c996560afea35f1e7d74)

文件联调复测（基于 [522e0ec](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/522e0ecb2eed49d1ffab14d8ebdfa05ae42518f2)）

**加载失败后再切换文件，未保存的修改还能保留吗？** [存储用例表](../tests/cases-storage.md) 的 L2 和 L5 分别检查错误文件和空台账。这次在同一进程中连续执行两步，检查第一次失败后程序是否仍记得未保存的修改。每次对照都用[原始样例](../data/storage/)的新副本。

1. 把 valid.txt、bad.txt、empty.txt 分别复制为 A.txt、B.txt、C.txt。用 A 启动，选 4 把 K02 改为 Lamp、Photo，暂不保存。
2. 选 1 读 B，收到第 7 行错误后，再选 1 读 C。分别输入 N 和 Y 做两次对照。选 8 查询 K01，选 12 保存，再核对三个文件。

| 版本与输入 | 切换结果 | 历史和写回结果 |
| --- | --- | --- |
| `593ca2e` 输入 N | 旧版在读到 C 时已切换，N 被当成下一条菜单输入 | 查不到 K01，保存目标是 C，A 中没有 Lamp |
| `522e0ec` 输入 N | 读 B 失败没有弹出确认，读 C 时才提示，输入 N 取消 | K01 两条历史都在，保存到 A，重启后仍查得到 Lamp |
| `522e0ec` 输入 Y | 确认放弃修改，加载空台账 | 查不到 K01，保存目标是 C，A 保持原样 |

三次对照中 B、C 都与原样例逐字节一致。C 原本就是空台账，因此仅比较文件长度分不清保存到了哪里，还要核对控制台显示的路径和重启后的 A。组员在 `09eba67` 中加入了未保存确认，加载成功后需经用户确认才会放弃未保存的修改。

**复测范围**　macOS arm64、Apple Clang 21、C++17。新版 C++ 断言通过 235 项（86、42、30、49、28）。四组 Python 测试共 20 项，19 项通过，固定暂存名冲突仍有 1 项预期失败。与 `593ca2e` 相比，新增了 4 项统计断言和 5 项菜单用例。未运行 Win32 窗口。

**仍待处理**　新版在 64 字节写入限制下保留了原文件。移开冲突目录后，同一进程可重试保存。关闭阶段单独失败尚未验证。非法 UTF-8 字节和 C1 控制字符仍可写回，两条已归还历史的借期可重叠，是否限制重叠仍待小组确认。

Codex 协助执行复测、比对输出和整理记录。本次仅补充文件模块的验证与文档，保留小组原有存储实现和菜单修复的归属。

### 16:24:26 · una-DmeuY · [522e0ec](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/522e0ecb2eed49d1ffab14d8ebdfa05ae42518f2)

更新统计测试用例表、设计稿与贡献表，记录分类存在性检查。

### 16:21:40 · una-DmeuY · [6309f04](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/6309f0456bcf123c9174d83ef77cb25657b610be)

test(reports): 分类统计先断言类别存在再核对数量

补齐上一轮遗留的类别存在性检查：原测试用 `if (category == ...)` 包住三列数量断言，预期类别缺失时会少执行断言却仍以 0 退出。新增 `findCategory`，先断言投影、音频、摄影存在（12-05 统计先断言音频存在），再核对数量；断言从 45 项增至 49 项。负向验证：把统计夹具中的“摄影”临时改成 `Sports`，旧测试 44 项通过、0 失败，新测试在“统计结果包含摄影类别”处失败（47 项通过、1 项失败）；恢复夹具后 MSVC C++17 下 49 项全部通过。本项修复与复测由 DeepSeek Harness 协助完成。本次修复提交后，个人累计 6 次提交，覆盖 12-23、12-27、12-29 三个日期（后续文档提交另计）。

涉及文件（节选）　test_reports.cpp

### 16:15:08 · xiaoxiongx0805-lgtm · [2f1fef9](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/2f1fef96ae0c8841fff0e01715f50a9867ab84c8)

重新排版日志内容，按北京时间倒序排列，单列 Codex 署名提交。

### 15:52:15 · xiaoxiongx0805-lgtm · [09eba67](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/09eba6775f97fc3923db99aca807c399145fc712)

fix(m3): 修复窄窗口控件重叠和控制台未保存修改丢失，补充回归测试与桌面开发记录

同步存储用例后对照旧版复现窄窗口裁切、重载丢失和未加载仍可编辑。文件按钮换行，七个操作按钮共享可用宽度。控制台先验证候选文件，确认后交换链表。新增 5 项菜单测试由旧版全部失败变为全部通过。09eba67 包含 Codex 辅助改动，实际系统缩放仍待检查。

涉及文件（节选）　contributions.md、dev-log.md、debug-cases.md 等 9 个文件

### 14:08:56 · rstqxq · [c56685e](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/c56685ed58821d4c1f44bba434e29ff8e37641fd)

docs(storage): 补充读写用例和失败重试记录，区分内存修改与磁盘结果

c56685e 补充 macOS 副本的写入受限与重试记录。单次内存归还成功不能证明磁盘已更新，需要重新打开核对。额外对照表明非法 UTF-8、部分控制字符及已结束借期重叠仍可能被接受。该提交只修改测试文档，未修复存储实现。

涉及文件（节选）　cases-storage.md

### 00:10:10 · xiaoxiongx0805-lgtm · [593ca2e](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/593ca2e80c464238d985792a698b1da6f0177844)

删除失效链接

涉及文件（节选）　README.md、dev-log.md

### 00:01:06 · xiaoxiongx0805-lgtm · [212a511](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/212a51165ff387496186517f3addfc0f73070e89)

Update contributions.md

移除早期报告与交付清单，保留桌面测试截图。

涉及文件（节选）　README.md、contributions.md、dev-log.md 等 10 个文件

## 2026-12-28

### 21:50:36 · xiaoxiongx0805-lgtm · [addd4d4](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/addd4d4b0b9e6ea77b7b95ab30534fbaa89c9369)

docs(m3): 暂缓 m3-final，标注为本人进度归档

2afc0e3 曾加入报告，本次将其定位为进度归档。

涉及文件（节选）　README.md、dev-log.md、desktop-integration.md 等 6 个文件

### 21:46:44 · xiaoxiongx0805-lgtm · [2afc0e3](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/2afc0e3aa46c47f977fdffca2957b8a09cd2d620)

docs(m3): 归档桌面集成说明、测试用例、设计报告与交付清单

涉及文件（节选）　README.md、contributions.md、dev-log.md 等 17 个文件

### 21:44:27 · xiaoxiongx0805-lgtm · [2dbc0dd](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/2dbc0dde94b892ad7bcccfedb92a496ee75b25ef)

feat(gui): 用 Win32 桌面界面接通本人负责的主窗口与集成

M1 拟用 Qt，开发机缺少该工具链，桌面版采用 Win32 公共控件。主窗口复用原有业务函数，三次启动的 56 项检查记录在集成用例中。

涉及文件（节选）　.gitignore、CMakeLists.txt、gui.manifest 等 5 个文件

### 21:44:03 · xiaoxiongx0805-lgtm · [1867da6](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/1867da6900051c183494fc79b8d354b7b4617322)

fix(console): 空白菜单输入不再误退出，补充菜单回归测试

主菜单空回车被当成退出。入口改为分别处理主菜单与筛选的默认值。

涉及文件（节选）　main.cpp、test_console_menu.py

### 19:11:38 · ElementaryEunectes · [9556eac](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/9556eac4ae00f7254a49b119000132908ed43454)

test(loans): 核对历史记录的集成断言并修正用例表

补充模块设计并复核保存重载后的历史。重复归还应保持原归还日，再次借出归还后两条记录均需保留。9556eac 将完整流程断言从 19 增至 28，同时修正借还用例表中失效的引用和数量。

涉及文件（节选）　dev-log.md、cases-loans.md、test_flow.cpp

### 18:08:23 · ElementaryEunectes · [69f2269](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/69f2269f41df8397eb64ea837bc33759ff68be37)

docs(loans): 补借还模块 M1 设计

涉及文件（节选）　ElementaryEunectes.md

### 15:15:37 · rstqxq · [9a55763](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/9a55763907f1b78909ead2a6a30bbfb5602498b5)

test(storage): 通过重启核对落盘结果，复现同名临时文件被移走的问题

保存测试通过重启核对文件，发现固定 .tmp 名会覆盖同名普通文件。9a55763 将该问题标记为预期失败。

涉及文件（节选）　test_storage_save.py

### 15:13:29 · rstqxq · [dea80b0](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/dea80b077297df8b2d43914792ffbe335d3c0d98)

test(storage): 验证加载出错时保留未保存修改和原文件路径

先修改内存再加载错误文件，检查旧历史、未保存名称与保存路径是否同时保留。

涉及文件（节选）　test_storage_load.py

## 2026-12-27

### 20:23:12 · rstqxq · [f65aced](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/f65aced1bc576779f03bfcfe393a7cd684b1a151)

docs(storage): 补充读写调用图，明确加载失败后链表和保存路径的归属

调用图划分职责，文件模块保护链表，入口维护路径。

涉及文件（节选）　rstqxq.md

### 20:22:33 · rstqxq · [b73304e](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/b73304e7b67215c189bd99f1697f3e71ef5c79c1)

test(storage): 增加只差末尾竖线的正反例和空台账，区分空字段与缺列

构造末尾只差一个竖线的两份数据。未还日期为空仍需五列，缺少分隔符则少一列。空台账另作合法样例。

涉及文件（节选）　bad.txt、empty.txt、valid.txt

### 11:57:10 · una-DmeuY · [8da6c01](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/8da6c018088d982cde98db4dee205b67e488d4d0)

docs(reports): 更新测试贡献记录与模块导航

涉及文件（节选）　README.md、contributions.md、dev-log.md

### 11:56:37 · una-DmeuY · [299e657](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/299e65758786cf1718cca5068055e912a5cc5cfc)

docs(reports): 增加测试用例表并更新设计稿测试覆盖

涉及文件（节选）　una-dmeuY.md、cases-reports.md

### 11:55:38 · una-DmeuY · [3c2325f](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/3c2325f2d3939f0b54a2c3421c9a7d1376007820)

test(reports): 补充空链表、同名排序和多条借用记录边界

在空链表、单结点、同名升降序和多笔历史条件下复测。统计断言从 36 增至 45，补用例表和导航。已有审查指出，若只在类别匹配时检查数量，漏掉类别可能不触发失败。此项仍需补充存在性断言。

涉及文件（节选）　test_reports.cpp

### 10:30:20 · xiaoxiongx0805-lgtm · [ec4f5ae](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/ec4f5aee3b39fc51f5c10e04ed6f053258a777bb)

Update README.md

涉及文件（节选）　README.md

### 10:28:31 · xiaoxiongx0805-lgtm · [67a3111](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/67a31114cf147f64298c573f2cbd4c7be319a260)

Update dev-log.md

涉及文件（节选）　dev-log.md

### 10:10:06 · xiaoxiongx0805-lgtm（合并） · [6c45712](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/6c457125d47f9b938fdac2d39419f016a8e97631)

Merge pull request #2 from xiaoxiongx0805-lgtm/fix/m2-save-path

补充运行说明并合入路径修复。旧版加载 B 失败后可能向 B 写回 A 的内容。修复提交 3006941 署名 Codex，合并提交 6c45712 的文件树与 M2 一致。组长负责集成与说明。 合并记录不重复计入个人提交次数。

### 09:50:54 · xiaoxiongx0805-lgtm · [ee622f6](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/ee622f68ca125b1aa1cee50b473d2eef7a0f6106)

Delete readmereadme

涉及文件（节选）　readmereadme

## 2026-12-26

### 10:40:38 · XieShuLeaf · [6f84ca0](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/6f84ca00d09b78f9e86515f24eee6533c1871a5f)

完善器材台账文档导航与个人贡献记录

补齐文档入口和贡献记录。台账回归共 42 项通过，最终打包仍待确认。

涉及文件（节选）　README.md、contributions.md、dev-log.md

## 2026-12-25

### 13:46:43 · XieShuLeaf · [57f167c](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/57f167c2081df4a825fbb484c6fd30104b7de19d)

补充器材台账M1模块设计与M2数据结构说明

补充链表结构和首尾结点处理。inventory.cpp 初始版本出自 cbbdbb8。

涉及文件（节选）　XieShuLeaf.md、equipment-ledger.md

### 12:33:09 · XieShuLeaf · [e6dd158](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/e6dd158405d1099adbf8cb25108edbaf70b79f68)

补充器材台账模块测试用例表

将台账边界输入与预期整理为测试用例表。

涉及文件（节选）　cases-inventory.md

## 2026-12-24

### 22:15:22 · XieShuLeaf · [afe4616](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/afe4616b2a746e5c9a838db053d7a7010124b4f0)

扩充器材台账边界测试：空链表、编号边界和历史记录限制

增加空链表、编号长度和历史记录限制测试，区分“已归还”和“可删除”。

涉及文件（节选）　test_inventory.cpp

### 21:13:43 · XieShuLeaf · [9087861](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/908786147c0e18a3bd56b6abe227875c7ae42c29)

修复 MSVC 下中文源码编译失败，为构建目标添加 /utf-8

MSVC 依赖系统代码页时出现 C4819，中文源码可能无法编译。9087861 为构建目标指定 /utf-8。

涉及文件（节选）　CMakeLists.txt

### 21:03:02 · XieShuLeaf · [ee749fd](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/ee749fdb8f7b65138b08fe0bc799f33455ca0b7e)

Update README.md

涉及文件（节选）　README.md

### 14:58:42 · xiaoxiongx0805-lgtm · [da6ba0b](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/da6ba0b579de7cfb6fe570448c54cf2fd1c1a7f9)

Update README.md

涉及文件（节选）　README.md

## 2026-12-23

### 23:01:40 · una-DmeuY · [188316b](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/188316bc4b012b5f0ed6c3766becc2d4d878efc0)

docs(m1): 记录排序统计模块设计贡献与开发日志

涉及文件（节选）　contributions.md、dev-log.md

### 23:01:13 · una-DmeuY · [3a0b867](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/3a0b8672e21c92eb2bf37a2cfcc78e2f0f67b651)

docs(m1): 增加排序、分类统计与逾期筛选模块设计

说明查询、稳定归并排序、分类统计和逾期的统一规则。未还且应还日早于查询日才算逾期，同名器材排序要保留原顺序。

涉及文件（节选）　una-dmeuY.md

### 22:25:22 · xiaoxiongx0805-lgtm · [9d84cf3](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/9d84cf3f06ac09e788501ad7415ec30c6c856f98)

Update README.md

涉及文件（节选）　README.md

### 22:00:18 · xiaoxiongx0805-lgtm · [ab22507](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/ab22507f832db432591136ab2d429a7db6493e42)

Update references to xiaoxiongxiong.md

个人设计稿改名后同步更新导航。

涉及文件（节选）　README.md、data-and-api.md、test_flow.cpp

### 22:00:00 · xiaoxiongx0805-lgtm · [745d373](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/745d373c16fc12f08693d1efc3883ef703d92d0b)

Rename 小熊熊.md to xiaoxiongxiong.md

涉及文件（节选）　xiaoxiongxiong.md、212.md"

### 21:44:19 · ElementaryEunectes · [cbbdbb8](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/cbbdbb8c97cadf2e4b7657f6dff850919fda2ed0)

feat: 补齐台账、文件、统计模块与控制台菜单

补齐台账、存储、报表、控制台和初始测试。按北京时间两次提交均为 12 月 23 日。

涉及文件（节选）　CMakeLists.txt、README.md、dev-log.md 等 17 个文件

### 21:44:15 · ElementaryEunectes · [b14257d](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/b14257df4422442cfc145d8561e7e3072dc14f42)

feat(loans): 实现借出、归还和历史查询

b14257d 实现借还与历史查询，借出前查找未归还记录，归还只更新对应结点。

涉及文件（节选）　contributions.md、dev-log.md、common.cpp 等 8 个文件

### 21:34:37 · xiaoxiongx0805-lgtm · [7e47f8d](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/7e47f8dd3a1057155ef50c6100e769d54864c78f)

补充第五位组员的 GitHub 账号

M1 标签对应本次提交。此后补交的设计稿按真实提交时间记录。

涉及文件（节选）　README.md

## 2026-12-22

### 23:14:58 · xiaoxiongx0805-lgtm · [6c8753f](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/6c8753f67df14181adda3e82d231308d43c08cd8)

更新小熊熊设计文档的导航链接

涉及文件（节选）　README.md、data-and-api.md

### 23:13:26 · xiaoxiongx0805-lgtm · [8334a7f](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/8334a7f736ad85dc302c0e376817320d8be0335f)

Rename docs/m1/system-design.md to docs/m1/system-design/小熊熊.md

涉及文件（节选）　system-design.md、212.md"

### 23:10:42 · xiaoxiongx0805-lgtm · [d4a559b](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/d4a559bfe9e3a1e27ea9a27e04dcf243d8c63f98)

组员看这个文件

涉及文件（节选）　readmereadme

### 22:57:36 · xiaoxiongx0805-lgtm · [c6a83aa](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/c6a83aa163c9a7827d66d6eefab318276eda0e06)

Delete final-course-project-2026 directory

涉及文件（节选）　README.md、sample-v1.txt、data-and-api.md 等 5 个文件

### 22:55:23 · xiaoxiongx0805-lgtm · [c1ca177](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/c1ca177aa145cb40db110e122684a02c68adf57b)

Rename sample-v1.txt to data/sample-v1.txt

涉及文件（节选）　sample-v1.txt、sample-v1.txt

### 22:54:54 · xiaoxiongx0805-lgtm · [fe76749](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/fe76749b1fb5d1467955df4462c1c38a1e205ad3)

Rename project_api.hpp to include/equipment/project_api.hpp

涉及文件（节选）　project_api.hpp、project_api.hpp

### 22:54:19 · xiaoxiongx0805-lgtm · [d03daaa](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/d03daaaec8fe035ad248d30dc0c4bfe9f21118aa)

Rename data-and-api.md to docs/m1/data-and-api.md

涉及文件（节选）　data-and-api.md、data-and-api.md

### 22:51:16 · xiaoxiongx0805-lgtm · [3b20a00](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/3b20a00049bfea2a8cbc04b9a393faef855e0c28)

统一 M1 数据格式、接口与文件导航

统一数据字段和公共接口，随后分别整理样例、头文件与数据说明的路径。

涉及文件（节选）　README.md、data-and-api.md、project_api.hpp 等 4 个文件

### 22:37:41 · xiaoxiongx0805-lgtm · [3e96fad](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/3e96fad20ae3e856b7da5537769b8a9bc3b7973c)

Add files via upload

涉及文件（节选）　README.md、sample-v1.txt、data-and-api.md 等 5 个文件

## 2026-12-07

### 17:23:09 · xiaoxiongx0805-lgtm · [c29704b](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/c29704b42b711e50432c3ab7293c70d5094079f7)

在初步分工中补充第四位组员账号

涉及文件（节选）　README.md

### 16:51:19 · xiaoxiongx0805-lgtm · [8237f08](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/8237f0846e391e5ad276697f4a160e5a77030b18)

更新器材借还系统方案和五人分工

确定社团器材借还场景，记录团队协作计划与初步分工。

涉及文件（节选）　README.md

### 16:20:17 · xiaoxiongx0805-lgtm · [edde5d0](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/edde5d0cd5904e75e69f34bad5374e4f5d338af6)

初始化课程设计协作说明和阶段计划

涉及文件（节选）　README.md

### 16:19:33 · xiaoxiongx0805-lgtm · [fc9a91d](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/fc9a91d959c21838bd03b880f4beb63e2c336b74)

Initial commit

涉及文件（节选）　README.md

## 提交统计与复测说明

截至验收代码 `b14605a`，按作者时间换算为北京时间，合并同一成员的两个 Git 署名。以下统计不含本次验收文档提交。

|账号|非合并记录数|日期数|日期|
|---|---:|---:|---|
|xiaoxiongx0805-lgtm|30|8|12-07、12-22、12-23、12-24、12-27、12-28、12-29、12-30|
|XieShuLeaf|6|3|12-24、12-25、12-26|
|rstqxq|6|3|12-27、12-28、12-29|
|ElementaryEunectes|6|3|12-23、12-28、12-29|
|una-DmeuY|7|3|12-23、12-27、12-29|

五人共 55 条，另有 4 条 Codex 署名记录和 1 条合并记录。五人的数量和日期均达到最低要求，每次提交的实质内容仍需结合差异与讲解核对。历史条目保留当时的测试结果，最终数据见[验收记录](m3/acceptance.md)。

## 附录 · Codex 署名提交

以下四条提交按时间倒序单列，不计入成员的个人提交次数。

### 2026-12-27 09:59:40 · Codex · [3006941](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/300694117ed13aea2d5f3ca03b7a31db748592c2)

fix(console): 仅在加载成功后切换保存路径，补充路径回归测试

涉及文件（节选）　README.md、dev-log.md、main.cpp 等 4 个文件

### 2026-12-25 13:38:37 · Codex · [d3609a2](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/d3609a2665a4c5a43261c77beb832bcd3ea53f79)

docs: 补充台账测试、控制台复测记录与五人分工建议

涉及文件（节选）　README.md、contributions.md、dev-log.md

### 2026-12-23 22:07:46 · Codex · [67f5bf1](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/67f5bf1049f3abf6a1730f19d8b5b52d5c0a62c3)

更新小组贡献表与控制台基线复查记录

涉及文件（节选）　contributions.md、dev-log.md

### 2026-12-22 22:17:18 · Codex · [8e7dee5](https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026/commit/8e7dee5893484ee75a4bfbf1783749447848ec35)

补充 M1 主窗口、功能模块和集成设计

涉及文件（节选）　README.md、system-design.md
