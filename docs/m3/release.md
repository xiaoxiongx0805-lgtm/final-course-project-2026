# M3 本人分工交付清单与校验

## 1. 版本定位

- 仓库：<https://github.com/xiaoxiongx0805-lgtm/final-course-project-2026>
- 最终版本：标签 **`m3-final`**（指向包含本文件的 `main` 最终提交；可用 `git checkout m3-final` 或 `git clone --branch m3-final` 获取）
- 设计报告 PDF：[docs/m3/report.pdf](report.pdf)（21 页，按课程设计报告模板章节编排，XeLaTeX 排版；SHA-256 `9a250d72fc235b69df620f4b8a65f3d9d53648af3ea7c014c51f3379550b0345`）
- 说明文档：[desktop-integration.md](desktop-integration.md)、[tests/cases-integration.md](../../tests/cases-integration.md)、[贡献表](../contributions.md)、[开发日志](../dev-log.md)

## 2. Windows x64 可执行文件

构建环境：Windows，MinGW-w64 g++ 16.2.0，C++17，`-O2 -static -static-libgcc -static-libstdc++ -s`。两个文件均为独立静态链接，仅依赖 Windows 自带系统 DLL / UCRT API 集，不需要另外安装 Qt 或 MinGW 运行库。

| 文件 | 用途 | 大小（字节） | SHA-256 |
| --- | --- | ---: | --- |
| `equipment_loan_gui.exe` | Win32 桌面版，图形窗口演示主入口 | `1212928` | `ca3f05cf36a01835cfd74a272cc8e9ffb9240b50d06fc5b83e7b8039ba184e59` |
| `equipment_loan.exe` | 控制台版，保留用于命令行/自动回归 | `1158144` | `85da0c83ef92f478f2effdf52d0784f6b7ad8e385c4076348732b16b0b2c3442` |

本地归档的二进制、报告 PDF、源码压缩包、编译运行说明、样例文件和 SHA-256 汇总放在仓库外的 `dist/submission/`；便携目录为 `dist/final-delivery-win64/` 与 `dist/final-delivery-win64.zip`。二进制不提交到 Git 历史，源码可从 `m3-final` 标签重新构建。**这些文件只在本地准备，未上传到超星。**

## 3. 课程材料对照（仅本地归档，未上传）

| 超星字段 | 准备提交的内容 |
| --- | --- |
| 仓库链接 | 上列 GitHub 仓库地址；最终版看 `m3-final` 标签 |
| 最终 commit hash 或 tag | `m3-final`（若平台要哈希，可填该标签指向的 `main` 提交哈希） |
| 设计报告 PDF | `design-report.pdf`，即仓库 [docs/m3/report.pdf](report.pdf) |
| 项目源码压缩包 | `final-course-project-2026-source.zip`，由 `m3-final` 对应工作副本打包，不含编译产物 |
| 可执行程序 | `equipment_loan_gui.exe`（主）；`equipment_loan.exe`（控制台版，另附） |
| 编译运行说明 | `编译运行说明.md` 与仓库 README、[桌面集成说明](desktop-integration.md) |
| 样例数据文件 | `sample-v1.txt`，即仓库 `data/sample-v1.txt` |

## 4. 复测入口与结果

- C++：`test_loans` 86、`test_inventory` 42、`test_storage` 30、`test_reports` 45、`test_flow` 28，共 **231 项断言通过，0 失败**。
- Python 回归：原有 `test_save_path` 3 项 OK、`test_storage_load` 4 项 OK、`test_storage_save` 3 项通过 + 1 项原已有 `expectedFailure`；新增 `test_console_menu` 4 项 OK。合计 15 个用例方法中 14 个通过、1 个为已知预期失败，unittest 退出码 0；静态发布版同样复跑。
- 桌面版：隔离样例副本三次启动，流程共 **56 个检查点通过**；图中界面与落盘文件均为实际运行结果。
- **范围说明：** @xiaoxiongx0805-lgtm 的 M3 改动仅涉及主窗口/菜单/输入校验/集成、对应测试、本人贡献与日志、报告与交付归档。`src/storage.cpp` 与其测试保持原状；其中“已有普通 `A.txt.tmp` 被截断并移走”的预期失败是 @rstqxq 已登记的存储模块缺陷，未在本轮越权修复。

## 5. 使用提醒

演示前将 `data/sample-v1.txt` 复制到临时目录，用“打开数据”或启动参数选择副本，避免演示借还直接改写仓库样例。桌面版默认查询日期为系统当天；要复核样例行状态的到期边界，可点击“设置查询日期”改为 `2026-12-06`：A01、A04 在库，A02 已逾期，A03 借出中。未创建或上传任何课程平台记录；个人讲解视频、真实学号姓名等需由组员按实际情况处理，本归档不编造此类个人信息。
