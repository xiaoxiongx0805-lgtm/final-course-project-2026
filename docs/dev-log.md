# 开发日志

## 2026-12-22 @ElementaryEunectes 借还模块

按 `docs/m1/data-and-api.md` 与 `include/equipment/project_api.hpp` 实现 `src/loans.cpp`。

**状态判定。** `Loan` 没有状态字段，是否借出中只能由未归还记录推导：`equipmentId` 相同且 `returnedOn` 为空。借出前的查重、归还时的定位都要遍历 `loanHead` 找到这条记录，不能只看器材本身。同一器材最多一条未归还记录，这个约束不写进结构体，靠 `borrowEquipment`、`returnEquipment` 和加载时的校验共同维持。

**归还。** `returnEquipment` 查找 `returnedOn` 为空的记录并填写归还日期；找不到时返回 `NotBorrowed`。接口的 `Error` 枚举没有单独的“重复归还”，考虑过归入 `AlreadyBorrowed`，但那是借出方向的错误码，语义不对，最后与“从未借出”统一为 `NotBorrowed`，界面需要区分时可以先用 `getLoanHistory` 看有没有记录。这里容易写错的是“取该器材最后一条记录并写入归还日期”：第一次归还后记录已经有 `returnedOn`，第二次调用仍会命中同一条并覆盖原归还日期，历史就被改坏了。按 `returnedOn` 为空查找才能保证重复归还不会改动已有记录。

**校验顺序。** 借出依次校验编号格式、借用人代号、日期格式与先后，再查器材是否存在、是否已有未归还记录。编号格式合法但查不到返回 `EquipmentNotFound`，格式不对返回 `InvalidField`；应还早于借出、归还早于借出都返回 `InvalidDate`。日期直接按字符串比较，前提是 `isValidDate` 已保证定长补零格式，否则（例如 `2026-2-3` 这种未补零的输入）比较结果不可靠，所以日期格式校验必须在先后比较之前。

**历史查询。** 文档要求参数校验失败时保留调用方原有的 `rows`，因此 `rows.clear()` 只能放在编号与器材校验之后；写在函数开头的话，器材不存在时输出向量就被清空了。返回顺序按 `loanHead` 的遍历顺序，不按日期重排。

**公共函数。** `isValidDate`、`clear` 在头文件里属于公共操作，目录规划没有指定文件，暂放 `src/common.cpp`。如果组长已在其他文件实现，删除 `src/common.cpp` 并调整编译列表即可。

**测试。** `tests/test_loans.cpp` 共 25 条用例、79 项断言，覆盖日期边界（2024/2000/2023/1900 年的 2 月 29 日、0000 年、未补零月份）、同日借还、重复借出与重复归还、归还后再借、历史顺序，以及校验失败时 `rows` 保持不变。`tests/run-tests.sh` 一条命令完成编译和运行。
