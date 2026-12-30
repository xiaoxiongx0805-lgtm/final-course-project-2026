#include "equipment/project_api.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

/* test_storage.cpp —— 文件加载与保存单元测试 */
using namespace equipment;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& name, const std::string& detail = "") {
    if (ok) { ++g_pass; std::cout << "  [PASS] " << name << std::endl; }
    else { ++g_fail; std::cout << "  [FAIL] " << name << (detail.empty() ? "" : " -> " + detail) << std::endl; }
}
static int eqCount(const ProjectData& d) {
    int n = 0; for (const EquipmentNode* p = d.equipmentHead; p; p = p->next) ++n; return n;
}
static int loanCount(const ProjectData& d) {
    int n = 0; for (const LoanNode* p = d.loanHead; p; p = p->next) ++n; return n;
}
static std::string readAll(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
static void writeAll(const std::filesystem::path& p, const std::string& s) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out.write(s.data(), static_cast<std::streamsize>(s.size()));
}
static void fillSample(ProjectData& d) {
    EquipmentNode* e1 = new EquipmentNode(); e1->value = Equipment{"A01", "便携投影仪", "投影"};
    EquipmentNode* e2 = new EquipmentNode(); e2->value = Equipment{"A02", "无线麦克风", "音频"};
    e1->next = e2; d.equipmentHead = e1;
    LoanNode* l1 = new LoanNode(); l1->value = Loan{"A01", "U01", "2026-12-01", "2026-12-05", ""};
    LoanNode* l2 = new LoanNode(); l2->value = Loan{"A02", "U02", "2026-12-01", "2026-12-05", "2026-12-04"};
    l1->next = l2; d.loanHead = l1;
}

int main() {
    std::cout << "===== 文件加载与保存单元测试 =====" << std::endl;
    const std::filesystem::path dir = "tests/tmp_storage";
    if (!std::filesystem::create_directory(dir)) {
        std::cerr << "测试目录已存在，拒绝覆盖：" << dir << std::endl;
        return 1;
    }

    std::cout << "\n[1] 保存格式与往返" << std::endl;
    ProjectData d;
    fillSample(d);
    const std::filesystem::path out = dir / "round.txt";
    Result r = saveData(out, d);
    check(r.error == Error::None && r.line == 0, "保存成功", std::to_string((int)r.error));
    const std::string expected =
        "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|便携投影仪|投影\nA02|无线麦克风|音频\n"
        "[LOANS]\nA01|U01|2026-12-01|2026-12-05|\nA02|U02|2026-12-01|2026-12-05|2026-12-04\n";
    check(readAll(out) == expected, "保存内容与格式 v1 一致（LF、无 BOM、未归还行末保留竖线）");
    check(!std::filesystem::exists(dir / ".equipment-stage-0"), "保存成功后暂存目录已清理");
    const auto targetDir = dir / "cannot-replace";
    std::filesystem::create_directory(targetDir);
    check(saveData(targetDir, d).error == Error::FileWriteFailed
          && std::filesystem::is_directory(targetDir)
          && !std::filesystem::exists(dir / ".equipment-stage-0"),
          "替换失败时保留原目录并清理本次暂存内容");
    ProjectData back;
    r = loadData(out, back);
    check(r.error == Error::None && eqCount(back) == 2 && loanCount(back) == 2, "重新加载成功");
    const LoanNode* l1 = back.loanHead; const LoanNode* l2 = l1 ? l1->next : nullptr;
    check(l1 && l1->value.returnedOn.empty() && l1->value.dueOn == "2026-12-05", "未归还记录往返一致");
    check(l2 && l2->value.returnedOn == "2026-12-04" && l2->value.borrowerCode == "U02", "已归还记录往返一致");
    check(back.equipmentHead && back.equipmentHead->next && back.equipmentHead->next->value.name == "无线麦克风",
          "器材字段往返一致");
    saveData(out, back);
    check(readAll(out) == expected, "加载后再保存内容不变");
    clear(d); clear(back);

    std::cout << "\n[2] 加载样例与容错输入" << std::endl;
    ProjectData s;
    r = loadData("data/sample-v1.txt", s);
    check(r.error == Error::None && eqCount(s) == 4 && loanCount(s) == 3, "加载 data/sample-v1.txt：4 件器材 3 条记录");
    check(s.loanHead && s.loanHead->value.equipmentId == "A02" && s.loanHead->value.returnedOn.empty(),
          "样例第一条借用记录为 A02 未归还");
    clear(s);

    const std::string body = "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|投影仪|投影\n[LOANS]\nA01|U01|2026-12-01|2026-12-05|\n";
    const std::filesystem::path f = dir / "crlf_bom.txt";
    writeAll(f, std::string("\xEF\xBB\xBF") + "EQUIPMENT_LOAN_V1\r\n\r\n[EQUIPMENT]\r\nA01|投影仪|投影\r\n\r\n[LOANS]\r\nA01|U01|2026-12-01|2026-12-05|\r\n\r\n");
    ProjectData t;
    r = loadData(f, t);
    check(r.error == Error::None && eqCount(t) == 1 && loanCount(t) == 1, "接受 BOM、CRLF 与空白行");
    clear(t);
    writeAll(f, "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\n[LOANS]\n");
    r = loadData(f, t);
    check(r.error == Error::None && eqCount(t) == 0 && loanCount(t) == 0, "允许空区段");
    clear(t);

    std::cout << "\n[3] 格式错误的行号" << std::endl;
    struct BadCase { const char* name; std::string text; unsigned int line; };
    const BadCase cases[] = {
        {"版本行错误 -> 第 1 行", "EQUIPMENT_LOAN_V2\n[EQUIPMENT]\n[LOANS]\n", 1},
        {"空文件 -> 第 1 行", "", 1},
        {"缺 [EQUIPMENT] -> 第 2 行", "EQUIPMENT_LOAN_V1\n[LOANS]\n", 2},
        {"缺 [LOANS] -> 末行下一行", "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|投影仪|投影\n", 4},
        {"器材列数不对 -> 第 3 行", "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|投影仪\n[LOANS]\n", 3},
        {"器材编号重复 -> 第 4 行", "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|投影仪|投影\nA01|麦克风|音频\n[LOANS]\n", 4},
        {"器材编号非法 -> 第 3 行", "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\na01|投影仪|投影\n[LOANS]\n", 3},
        {"借用引用不存在器材 -> 第 5 行", "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|投影仪|投影\n[LOANS]\nA09|U01|2026-12-01|2026-12-05|\n", 5},
        {"借用日期非法 -> 第 5 行", "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|投影仪|投影\n[LOANS]\nA01|U01|2026-02-30|2026-12-05|\n", 5},
        {"应还早于借出 -> 第 5 行", "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|投影仪|投影\n[LOANS]\nA01|U01|2026-12-05|2026-12-01|\n", 5},
        {"归还早于借出 -> 第 5 行", "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|投影仪|投影\n[LOANS]\nA01|U01|2026-12-05|2026-12-10|2026-12-04\n", 5},
        {"未归还行缺末尾竖线 -> 第 5 行", "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|投影仪|投影\n[LOANS]\nA01|U01|2026-12-01|2026-12-05\n", 5},
        {"同一器材两条未归还 -> 第 6 行", "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|投影仪|投影\n[LOANS]\nA01|U01|2026-12-01|2026-12-05|\nA01|U02|2026-12-02|2026-12-06|\n", 6},
        {"[LOANS] 后出现区段标记 -> 第 6 行", "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|投影仪|投影\n[LOANS]\nA01|U01|2026-12-01|2026-12-05|\n[EQUIPMENT]\n", 6},
    };
    for (const BadCase& c : cases) {
        writeAll(f, c.text);
        ProjectData bad;
        r = loadData(f, bad);
        check(r.error == Error::InvalidFileFormat && r.line == c.line, c.name,
              "error=" + std::to_string((int)r.error) + " line=" + std::to_string(r.line));
        clear(bad);
    }

    std::cout << "\n[4] 失败时保留原数据与错误码" << std::endl;
    ProjectData keep;
    fillSample(keep);
    writeAll(f, "EQUIPMENT_LOAN_V1\n[EQUIPMENT]\nA01|投影仪\n[LOANS]\n");
    r = loadData(f, keep);
    check(r.error == Error::InvalidFileFormat && r.line == 3, "坏文件返回 InvalidFileFormat 行号 3");
    check(eqCount(keep) == 2 && loanCount(keep) == 2, "加载失败后原链表不变");
    clear(keep);

    ProjectData empty;
    r = loadData(dir / "not_exist.txt", empty);
    check(r.error == Error::FileOpenFailed && r.line == 0, "文件不存在 -> FileOpenFailed，line 为 0");
    r = saveData(dir / "no_such_dir" / "x.txt", empty);
    check(r.error == Error::FileWriteFailed && r.line == 0, "保存到不存在目录 -> FileWriteFailed");

    std::filesystem::remove_all(dir);
    std::cout << "\n===== 测试结束：通过 " << g_pass << " 项，失败 " << g_fail << " 项 =====" << std::endl;
    return g_fail == 0 ? 0 : 1;
}
