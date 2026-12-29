#include "equipment/project_api.hpp"

#include <iostream>
#include <string>
#include <vector>

/* ============================================================
 * test_loans.cpp —— 借还模块单元测试（@ElementaryEunectes）
 * 被测：src/loans.cpp（borrowEquipment / returnEquipment / getLoanHistory）
 *       src/common.cpp（isValidDate / clear）
 * 编译：g++ -std=c++17 -Wall -Wextra -Iinclude \
 *          src/common.cpp src/loans.cpp tests/test_loans.cpp -o tests/test_loans.exe
 * ============================================================ */

using namespace equipment;

static int g_pass = 0;
static int g_fail = 0;

static void check(bool ok, const std::string& name, const std::string& detail = "") {
    if (ok) {
        ++g_pass;
        std::cout << "  [PASS] " << name << std::endl;
    } else {
        ++g_fail;
        std::cout << "  [FAIL] " << name;
        if (!detail.empty()) {
            std::cout << "  -> " << detail;
        }
        std::cout << std::endl;
    }
}

static const char* errorName(Error error) {
    switch (error) {
        case Error::None: return "None";
        case Error::InvalidField: return "InvalidField";
        case Error::InvalidDate: return "InvalidDate";
        case Error::DuplicateId: return "DuplicateId";
        case Error::EquipmentNotFound: return "EquipmentNotFound";
        case Error::AlreadyBorrowed: return "AlreadyBorrowed";
        case Error::NotBorrowed: return "NotBorrowed";
        case Error::HasLoanHistory: return "HasLoanHistory";
        default: return "Other";
    }
}

static void appendEquipment(ProjectData& data, const std::string& id,
                            const std::string& name, const std::string& category) {
    EquipmentNode* node = new EquipmentNode();
    node->value.id = id;
    node->value.name = name;
    node->value.category = category;
    node->next = nullptr;
    if (data.equipmentHead == nullptr) {
        data.equipmentHead = node;
        return;
    }
    EquipmentNode* tail = data.equipmentHead;
    while (tail->next != nullptr) {
        tail = tail->next;
    }
    tail->next = node;
}

static void appendLoanNode(ProjectData& data, const std::string& equipmentId,
                           const std::string& borrowerCode, const std::string& borrowedOn,
                           const std::string& dueOn, const std::string& returnedOn) {
    LoanNode* node = new LoanNode();
    node->value.equipmentId = equipmentId;
    node->value.borrowerCode = borrowerCode;
    node->value.borrowedOn = borrowedOn;
    node->value.dueOn = dueOn;
    node->value.returnedOn = returnedOn;
    node->next = nullptr;
    if (data.loanHead == nullptr) {
        data.loanHead = node;
        return;
    }
    LoanNode* tail = data.loanHead;
    while (tail->next != nullptr) {
        tail = tail->next;
    }
    tail->next = node;
}

static int loanCount(const ProjectData& data) {
    int n = 0;
    for (const LoanNode* node = data.loanHead; node != nullptr; node = node->next) {
        ++n;
    }
    return n;
}

static int equipmentCount(const ProjectData& data) {
    int n = 0;
    for (const EquipmentNode* node = data.equipmentHead; node != nullptr; node = node->next) {
        ++n;
    }
    return n;
}

int main() {
    std::cout << "===== 借还模块单元测试（project_api.hpp） =====" << std::endl;

    /* ---------------- [1] 日期校验 ---------------- */
    std::cout << "\n[1] isValidDate" << std::endl;
    check(isValidDate("2026-12-06"), "普通日期 2026-12-06 有效");
    check(isValidDate("2024-02-29"), "闰年 2024-02-29 有效");
    check(!isValidDate("2023-02-29"), "平年 2023-02-29 无效");
    check(!isValidDate("1900-02-29"), "1900 不是闰年（整百非 400）");
    check(isValidDate("2000-02-29"), "2000 是闰年（能被 400 整除）");
    check(!isValidDate("2026-04-31"), "4 月 31 日无效");
    check(!isValidDate("2026-13-01"), "13 月无效");
    check(!isValidDate("2026-00-10"), "0 月无效");
    check(!isValidDate("2026-12-00"), "0 日无效");
    check(!isValidDate("0000-01-01"), "年份 0000 无效");
    check(isValidDate("0001-01-01"), "年份 0001 有效");
    check(isValidDate("9999-12-31"), "年份 9999 有效");
    check(!isValidDate("2026-1-01"), "月份不补零无效");
    check(!isValidDate("2026/12/01"), "分隔符不是连字符无效");
    check(!isValidDate("2026-12-01 "), "末尾带空格无效");
    check(!isValidDate(""), "空串无效");

    /* ---------------- [2] clear ---------------- */
    std::cout << "\n[2] clear" << std::endl;
    {
        ProjectData data;
        appendEquipment(data, "A01", "便携投影仪", "投影");
        appendEquipment(data, "A02", "无线麦克风", "音频");
        appendLoanNode(data, "A01", "U01", "2026-12-01", "2026-12-05", "");
        check(equipmentCount(data) == 2 && loanCount(data) == 1, "clear 前两条链表各有结点");
        clear(data);
        check(data.equipmentHead == nullptr, "clear 后器材头指针为空");
        check(data.loanHead == nullptr, "clear 后借用记录头指针为空");
        clear(data);
        check(data.equipmentHead == nullptr && data.loanHead == nullptr, "对空数据重复 clear 安全");
    }

    /* ---------------- [3] 借出成功 ---------------- */
    std::cout << "\n[3] 借出成功与尾插顺序" << std::endl;
    {
        ProjectData data;
        appendEquipment(data, "A01", "便携投影仪", "投影");
        appendEquipment(data, "A02", "无线麦克风", "音频");
        Result r = borrowEquipment(data, "A01", "U01", "2026-12-01", "2026-12-05");
        check(r.error == Error::None && r.line == 0, "A01 借出返回 None", errorName(r.error));
        check(loanCount(data) == 1, "借用链表新增 1 条记录");
        const LoanNode* first = data.loanHead;
        check(first != nullptr && first->value.equipmentId == "A01"
                  && first->value.borrowerCode == "U01"
                  && first->value.borrowedOn == "2026-12-01"
                  && first->value.dueOn == "2026-12-05",
              "记录字段与输入一致");
        check(first != nullptr && first->value.returnedOn.empty(), "新记录 returnedOn 为空");
        check(equipmentCount(data) == 2, "借出不增删器材结点");

        r = borrowEquipment(data, "A02", "U02", "2026-12-03", "2026-12-03");
        check(r.error == Error::None, "应还日期等于借出日期允许借出", errorName(r.error));
        check(loanCount(data) == 2 && data.loanHead->next != nullptr
                  && data.loanHead->next->value.equipmentId == "A02",
              "第二条记录追加在链表尾部");
        check(data.loanHead != nullptr && data.loanHead->value.equipmentId == "A01",
              "链表头仍是第一条记录");
        clear(data);
    }

    /* ---------------- [4] 借出参数与状态校验 ---------------- */
    std::cout << "\n[4] 借出异常" << std::endl;
    {
        ProjectData data;
        appendEquipment(data, "A01", "便携投影仪", "投影");
        appendEquipment(data, "A02", "无线麦克风", "音频");
        Result r;
        r = borrowEquipment(data, "", "U01", "2026-12-01", "2026-12-05");
        check(r.error == Error::InvalidField, "空编号 -> InvalidField", errorName(r.error));
        r = borrowEquipment(data, "a01", "U01", "2026-12-01", "2026-12-05");
        check(r.error == Error::InvalidField, "小写编号 -> InvalidField", errorName(r.error));
        r = borrowEquipment(data, "A01 ", "U01", "2026-12-01", "2026-12-05");
        check(r.error == Error::InvalidField, "编号带尾随空格 -> InvalidField", errorName(r.error));
        r = borrowEquipment(data, "ABCDEFGHIJKLMNOPQ", "U01", "2026-12-01", "2026-12-05");
        check(r.error == Error::InvalidField, "编号超过 16 位 -> InvalidField", errorName(r.error));
        r = borrowEquipment(data, "A|01", "U01", "2026-12-01", "2026-12-05");
        check(r.error == Error::InvalidField, "编号含竖线 -> InvalidField", errorName(r.error));

        r = borrowEquipment(data, "A01", "", "2026-12-01", "2026-12-05");
        check(r.error == Error::InvalidField, "空借用人代号 -> InvalidField", errorName(r.error));
        r = borrowEquipment(data, "A01", " U01", "2026-12-01", "2026-12-05");
        check(r.error == Error::InvalidField, "借用人代号带前导空格 -> InvalidField", errorName(r.error));
        r = borrowEquipment(data, "A01", "U01 ", "2026-12-01", "2026-12-05");
        check(r.error == Error::InvalidField, "借用人代号带尾随空格 -> InvalidField", errorName(r.error));
        r = borrowEquipment(data, "A01", "U|01", "2026-12-01", "2026-12-05");
        check(r.error == Error::InvalidField, "借用人代号含竖线 -> InvalidField", errorName(r.error));
        r = borrowEquipment(data, "A01", "U\t01", "2026-12-01", "2026-12-05");
        check(r.error == Error::InvalidField, "借用人代号含 Tab -> InvalidField", errorName(r.error));
        r = borrowEquipment(data, "A01", "U\n01", "2026-12-01", "2026-12-05");
        check(r.error == Error::InvalidField, "借用人代号含换行 -> InvalidField", errorName(r.error));

        r = borrowEquipment(data, "A01", "U01", "2026-02-30", "2026-03-05");
        check(r.error == Error::InvalidDate, "借出日期 2026-02-30 -> InvalidDate", errorName(r.error));
        r = borrowEquipment(data, "A01", "U01", "2026-12-01", "2026-13-01");
        check(r.error == Error::InvalidDate, "应还日期 13 月 -> InvalidDate", errorName(r.error));
        r = borrowEquipment(data, "A01", "U01", "2026-12-01", "2026-11-30");
        check(r.error == Error::InvalidDate, "应还日期早于借出日期 -> InvalidDate", errorName(r.error));
        r = borrowEquipment(data, "A99", "U01", "2026-12-01", "2026-12-05");
        check(r.error == Error::EquipmentNotFound, "编号格式合法但不存在 -> EquipmentNotFound", errorName(r.error));
        check(loanCount(data) == 0, "以上失败均未新增记录");

        r = borrowEquipment(data, "A01", "U01", "2026-12-01", "2026-12-05");
        check(r.error == Error::None, "A01 首次借出成功");
        r = borrowEquipment(data, "A01", "U02", "2026-12-02", "2026-12-06");
        check(r.error == Error::AlreadyBorrowed, "重复借出 -> AlreadyBorrowed", errorName(r.error));
        check(loanCount(data) == 1, "重复借出未新增记录");
        check(data.loanHead != nullptr && data.loanHead->value.borrowerCode == "U01",
              "重复借出不覆盖原借用人");

        r = borrowEquipment(data, "", "U01", "bad-date", "bad-date");
        check(r.error == Error::InvalidField, "编号非法且日期非法时先报 InvalidField", errorName(r.error));
        r = borrowEquipment(data, "A02", "U01", "bad-date", "2026-12-05");
        check(r.error == Error::InvalidDate, "日期非法优先于器材状态判断", errorName(r.error));
        clear(data);
    }

    /* ---------------- [5] 归还 ---------------- */
    std::cout << "\n[5] 归还" << std::endl;
    {
        ProjectData data;
        appendEquipment(data, "A01", "便携投影仪", "投影");
        appendEquipment(data, "A02", "无线麦克风", "音频");
        appendLoanNode(data, "A01", "U01", "2026-12-01", "2026-12-05", "");

        Result r = returnEquipment(data, "A01", "2026-12-04");
        check(r.error == Error::None && r.line == 0, "A01 归还成功", errorName(r.error));
        check(data.loanHead != nullptr && data.loanHead->value.returnedOn == "2026-12-04",
              "归还在当前未归还记录上填写 returnedOn");
        check(data.loanHead != nullptr && data.loanHead->value.borrowedOn == "2026-12-01"
                  && data.loanHead->value.dueOn == "2026-12-05"
                  && data.loanHead->value.borrowerCode == "U01",
              "归还只改 returnedOn，借出信息保留");
        check(loanCount(data) == 1, "归还后记录仍保留在链表中");

        r = returnEquipment(data, "A01", "2026-12-05");
        check(r.error == Error::NotBorrowed, "重复归还 -> NotBorrowed", errorName(r.error));
        check(data.loanHead != nullptr && data.loanHead->value.returnedOn == "2026-12-04",
              "重复归还不覆盖原归还日期");

        r = returnEquipment(data, "A02", "2026-12-04");
        check(r.error == Error::NotBorrowed, "归还从未借出的器材 -> NotBorrowed", errorName(r.error));
        r = returnEquipment(data, "A99", "2026-12-04");
        check(r.error == Error::EquipmentNotFound, "归还不存在的器材 -> EquipmentNotFound", errorName(r.error));
        r = returnEquipment(data, "A01", "2026-12-32");
        check(r.error == Error::InvalidDate, "归还日期非法 -> InvalidDate", errorName(r.error));
        r = returnEquipment(data, "a01", "2026-12-04");
        check(r.error == Error::InvalidField, "归还编号格式非法 -> InvalidField", errorName(r.error));

        appendLoanNode(data, "A02", "U02", "2026-12-03", "2026-12-10", "");
        r = returnEquipment(data, "A02", "2026-12-02");
        check(r.error == Error::InvalidDate, "归还日期早于借出日期 -> InvalidDate", errorName(r.error));
        check(data.loanHead->next != nullptr && data.loanHead->next->value.returnedOn.empty(),
              "归还失败时记录保持未归还");
        r = returnEquipment(data, "A02", "2026-12-03");
        check(r.error == Error::None, "归还日期等于借出日期允许归还", errorName(r.error));
        clear(data);
    }

    /* ---------------- [6] 归还后再次借出与历史累积 ---------------- */
    std::cout << "\n[6] 归还后再次借出" << std::endl;
    {
        ProjectData data;
        appendEquipment(data, "A01", "便携投影仪", "投影");
        Result r = borrowEquipment(data, "A01", "U01", "2026-12-01", "2026-12-05");
        check(r.error == Error::None, "第一次借出成功", errorName(r.error));
        r = returnEquipment(data, "A01", "2026-12-05");
        check(r.error == Error::None, "第一次归还成功", errorName(r.error));
        r = borrowEquipment(data, "A01", "U07", "2026-12-06", "2026-12-10");
        check(r.error == Error::None, "归还后可再次借出", errorName(r.error));
        check(loanCount(data) == 2, "两次借出对应两条记录");
        std::vector<Loan> rows;
        r = getLoanHistory(data, "A01", rows);
        check(r.error == Error::None && rows.size() == 2, "历史返回 2 条", std::to_string(rows.size()));
        check(rows.size() == 2 && rows[0].borrowerCode == "U01" && rows[0].returnedOn == "2026-12-05",
              "第 1 条为已归还记录");
        check(rows.size() == 2 && rows[1].borrowerCode == "U07" && rows[1].returnedOn.empty(),
              "第 2 条为当前未归还记录");
        clear(data);
    }

    /* ---------------- [7] 历史查询 ---------------- */
    std::cout << "\n[7] 历史查询" << std::endl;
    {
        ProjectData data;
        appendEquipment(data, "A01", "便携投影仪", "投影");
        appendEquipment(data, "A03", "相机三脚架", "摄影");
        appendLoanNode(data, "A01", "U02", "2026-12-10", "2026-12-15", "");
        appendLoanNode(data, "A03", "U03", "2026-12-11", "2026-12-12", "2026-12-12");
        appendLoanNode(data, "A01", "U01", "2026-12-01", "2026-12-05", "2026-12-05");

        std::vector<Loan> rows;
        rows.push_back(Loan());
        Result r = getLoanHistory(data, "A03", rows);
        check(r.error == Error::None && rows.size() == 1 && rows[0].equipmentId == "A03",
              "A03 历史只含自己的 1 条记录", std::to_string(rows.size()));

        rows.push_back(Loan());
        r = getLoanHistory(data, "A01", rows);
        check(r.error == Error::None && rows.size() == 2, "A01 历史覆盖输出向量为 2 条",
              std::to_string(rows.size()));
        check(rows.size() == 2 && rows[0].borrowerCode == "U02" && rows[1].borrowerCode == "U01",
              "历史按借用链表顺序返回，不按日期排序");
        check(rows.size() == 2 && rows[0].returnedOn.empty() && rows[1].returnedOn == "2026-12-05",
              "历史同时包含未归还与已归还记录");

        rows.push_back(Loan());
        rows.push_back(Loan());
        r = getLoanHistory(data, "A99", rows);
        check(r.error == Error::EquipmentNotFound, "不存在的器材 -> EquipmentNotFound", errorName(r.error));
        check(rows.size() == 4, "失败时保留输出向量原内容", std::to_string(rows.size()));
        r = getLoanHistory(data, "a01", rows);
        check(r.error == Error::InvalidField, "编号非法 -> InvalidField", errorName(r.error));
        check(rows.size() == 4, "编号非法时保留输出向量原内容", std::to_string(rows.size()));

        appendEquipment(data, "A04", "补光灯", "摄影");
        rows.assign(1, Loan());
        r = getLoanHistory(data, "A04", rows);
        check(r.error == Error::None && rows.empty(), "器材存在但无历史：成功且输出为空");
        clear(data);
    }

    /* ---------------- [8] 编号边界与返回值副本 ---------------- */
    std::cout << "\n[8] 编号边界与历史副本" << std::endl;
    {
        ProjectData data;
        appendEquipment(data, "ABCDEFGHIJKLMNOP", "16 位编号器材", "测试");
        appendEquipment(data, "1A", "数字开头器材", "测试");
        appendEquipment(data, "A-1", "带连字符器材", "测试");
        Result r = borrowEquipment(data, "ABCDEFGHIJKLMNOP", "U 01", "2026-12-01", "2026-12-02");
        check(r.error == Error::None, "16 位编号、代号内部含空格可以借出", errorName(r.error));
        r = borrowEquipment(data, "ABCDEFGHIJKLMNOPQ", "U01", "2026-12-01", "2026-12-02");
        check(r.error == Error::InvalidField, "17 位编号 -> InvalidField", errorName(r.error));
        r = borrowEquipment(data, "-A1", "U01", "2026-12-01", "2026-12-02");
        check(r.error == Error::InvalidField, "连字符开头 -> InvalidField", errorName(r.error));
        r = borrowEquipment(data, "1A", "U01", "2026-12-01", "2026-12-02");
        check(r.error == Error::None, "数字开头编号可以借出", errorName(r.error));
        r = borrowEquipment(data, "A-1", "U01", "2026-12-01", "2026-12-02");
        check(r.error == Error::None, "带连字符编号可以借出", errorName(r.error));

        std::vector<Loan> rows;
        r = getLoanHistory(data, "ABCDEFGHIJKLMNOP", rows);
        check(r.error == Error::None && rows.size() == 1, "取回 16 位编号器材的历史");
        rows[0].returnedOn = "2099-01-01";
        rows.clear();
        r = getLoanHistory(data, "ABCDEFGHIJKLMNOP", rows);
        check(rows.size() == 1 && rows[0].returnedOn.empty(), "历史返回的是副本，改它不影响链表");
        clear(data);
    }

    /* ---------------- [9] 多器材交替借还与重复归还不改写历史 ---------------- */
    std::cout << "\n[9] 多器材交替借还与重复归还" << std::endl;
    {
        ProjectData data;
        appendEquipment(data, "A01", "投影仪", "投影");
        appendEquipment(data, "A02", "麦克风", "音频");
        Result r = borrowEquipment(data, "A01", "U01", "2026-12-01", "2026-12-05");
        check(r.error == Error::None, "A01 借给 U01");
        r = borrowEquipment(data, "A02", "U02", "2026-12-02", "2026-12-06");
        check(r.error == Error::None, "A02 借给 U02");
        r = returnEquipment(data, "A01", "2026-12-04");
        check(r.error == Error::None, "A01 提前归还");
        r = returnEquipment(data, "A01", "2026-12-08");
        check(r.error == Error::NotBorrowed, "A01 重复归还被拒");
        std::vector<Loan> rows;
        r = getLoanHistory(data, "A01", rows);
        check(rows.size() == 1 && rows[0].returnedOn == "2026-12-04", "重复归还后 A01 原归还日期不变");
        r = getLoanHistory(data, "A02", rows);
        check(rows.size() == 1 && rows[0].returnedOn.empty(), "A02 仍为未归还");
        r = borrowEquipment(data, "A01", "U05", "2026-12-05", "2026-12-08");
        check(r.error == Error::None, "A01 归还后再借给 U05");
        r = returnEquipment(data, "A02", "2026-12-06");
        check(r.error == Error::None, "A02 归还");
        r = returnEquipment(data, "A01", "2026-12-07");
        check(r.error == Error::None, "A01 第二次归还");
        r = getLoanHistory(data, "A01", rows);
        check(rows.size() == 2 && rows[0].borrowerCode == "U01" && rows[0].returnedOn == "2026-12-04"
                  && rows[1].borrowerCode == "U05" && rows[1].returnedOn == "2026-12-07",
              "A01 两次记录按顺序，归还日期互不影响");
        r = getLoanHistory(data, "A02", rows);
        check(rows.size() == 1 && rows[0].borrowerCode == "U02" && rows[0].returnedOn == "2026-12-06",
              "A02 历史仍只有自己的一条");
        int total = 0;
        for (const LoanNode* n = data.loanHead; n != nullptr; n = n->next) {
            ++total;
        }
        check(total == 3, "借用链表共 3 条记录");
        clear(data);
    }

    /* ---------------- [10] 历史借期重叠（P2-03 口径：不按区间重叠拒绝） ---------------- */
    std::cout << "\n[10] 历史借期重叠" << std::endl;
    {
        ProjectData data;
        appendEquipment(data, "A01", "投影仪", "投影");
        Result r = borrowEquipment(data, "A01", "U01", "2026-12-01", "2026-12-10");
        check(r.error == Error::None, "第一条借出成功（应还 12-10）");
        r = returnEquipment(data, "A01", "2026-12-03");
        check(r.error == Error::None, "第一条提前归还");
        std::vector<Loan> rows;
        r = getLoanHistory(data, "A01", rows);
        check(r.error == Error::None && rows.size() == 1 && rows[0].returnedOn == "2026-12-03",
              "归还后再借之前历史 1 条已归还");
        r = borrowEquipment(data, "A01", "U02", "2026-12-04", "2026-12-08");
        check(r.error == Error::None, "前一条应还日期之前再次借出，允许");
        r = returnEquipment(data, "A01", "2026-12-05");
        check(r.error == Error::None, "第二条归还成功");
        r = getLoanHistory(data, "A01", rows);
        check(r.error == Error::None && rows.size() == 2 && rows[0].borrowedOn == "2026-12-01"
                  && rows[1].borrowedOn == "2026-12-04" && rows[1].returnedOn == "2026-12-05"
                  && rows[0].returnedOn == "2026-12-03",
              "两条已归还记录按顺序保留，借期可比前一条应还日期早");
        clear(data);
    }

    std::cout << "\n===== 测试结束：通过 " << g_pass << " 项，失败 " << g_fail
              << " 项 =====" << std::endl;
    return g_fail == 0 ? 0 : 1;
}
