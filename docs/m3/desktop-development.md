# 社团器材借还与逾期管理系统 · 桌面应用开发说明

桌面版供社团器材管理员在一台 Windows 电脑上使用。一次打开一份台账，修改先保存在内存中，点击“保存数据”后写回原文件。请用样例副本演示，避免多个程序同时编辑同一文件。

## 如何从源码运行

M1 设计稿曾计划使用 Qt。M3 开发环境已有 MinGW，缺少 Qt 工具链，因此采用 Win32 公共控件。桌面版和控制台版共用 [C++17 接口](../../include/equipment/project_api.hpp)，各自拥有入口函数。构建时只选一个入口。

在仓库根目录打开 PowerShell，确认可使用 MinGW 的 g++ 和 windres。建议使用相对路径，避免部分链接器无法识别中文目录名。

```powershell
New-Item -ItemType Directory -Force build | Out-Null
windres -I src src/gui.rc -O coff -o build/gui_res.o
g++ -std=c++17 -O2 -static -Iinclude src/common.cpp src/inventory.cpp src/storage.cpp src/loans.cpp src/reports.cpp src/gui_main.cpp build/gui_res.o -mwindows -municode -o build/equipment_loan_gui.exe -lcomctl32 -lcomdlg32 -lshell32 -lole32 -luuid -lgdi32
Copy-Item data/sample-v1.txt build/demo.txt -ErrorAction Stop -Confirm
.\build\equipment_loan_gui.exe build/demo.txt
```

复制前请确认目标文件名未被占用。资源脚本 [gui.rc](../../src/gui.rc) 嵌入 [应用清单](../../src/gui.manifest)，启用公共控件第 6 版。静态链接参数用于减少额外的 MinGW 运行库依赖。使用 CMake 时，Windows 桌面目标名为 `equipment_loan_gui`，运行库取决于构建配置。

## 主窗口怎样调用业务模块

[gui_main.cpp](../../src/gui_main.cpp) 负责窗口、表单和操作反馈。器材、借用记录分别存放在 `ProjectData` 的两条手写单链表中。窗口只用查询结果显示表格，刷新时按器材编号恢复选中项，避免排序后操作错行。

```mermaid
flowchart TD
    A[wWinMain] --> B[MainWindow::create]
    B --> C[创建菜单、控件与初始布局]
    A --> D[Windows 消息循环]
    D --> E[windowProc → handleMessage]
    E -->|WM_SIZE| F[layoutControls]
    E -->|文件| G[loadPath / saveCurrent]
    G --> H[loadData / saveData]
    E -->|借还| I[promptBorrow / promptReturn]
    I --> J[borrowEquipment / returnEquipment]
    J -->|操作成功| K[refresh → queryEquipment]
    E -->|查询或筛选| K
    K --> L[更新列表、按钮和状态栏]
```

| 操作 | 界面处理 | 核心函数 |
|---|---|---|
| 新增、编辑、删除 | 读取表单或选中行，显示失败原因 | `addEquipment`、`updateEquipment`、`removeEquipment` |
| 借出、归还 | 在库时可借出，借出中或已逾期时可归还 | `borrowEquipment`、`returnEquipment` |
| 历史、统计 | 用只读表格展示记录或各类别数量 | `getLoanHistory`、`countByCategory` |
| 排序 | 重排器材链表，标记未保存并刷新 | `sortEquipment` |

### 一次借出如何完成

1. 选中在库的 A01，点击“借出登记”。器材编号只读，借出日期默认为当天，应还日期默认为七天后。
2. `promptBorrow` 去掉输入两端空白，将表单值交给 `borrowEquipment`。应还日期早于借出日期时，显示错误并允许修改原输入。
3. 登记成功后，`dirty_` 置为真，标题出现星号。刷新列表时，以当前查询日期判断是否逾期。查询日期只用于比较应还日期，不能还原某天的历史库存。
4. 按 Ctrl+S 保存。保存失败时保留修改，检查目录写入权限后重试。关闭窗口或打开其他文件时，如果仍有未保存修改，默认选择保留当前数据。

## 窗口尺寸与验证边界

顶部日期和文件按钮间距不足时，文件按钮移到下一行，列表同步下移。底部七个按钮平分可用宽度，每个最多 134 个逻辑像素。末列按剩余空间重新计算，保留日期所需的最小宽度。

程序启动时读取系统 DPI，采用系统级缩放。跨屏移动时由 Windows 处理缩放，未实现逐显示器重新排版。旧版截图用于说明功能，窄窗口尺寸测试见[调试记录](debug-cases.md)。尚需在实际的 125% 缩放环境下检查文字清晰度和弹窗。

## 相关材料

[数据格式](../m1/data-and-api.md) · [集成用例](../../tests/cases-integration.md) · [存储用例](../../tests/cases-storage.md) · [开发日志](../dev-log.md) · [功能截图](images/)
