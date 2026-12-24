#include "equipment/project_api.hpp"

#include <iostream>
#include <string>

/* test_inventory.cpp —— 器材台账单元测试 */
using namespace equipment;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& name, const std::string& detail = "") {
    if (ok) { ++g_pass; std::cout << "  [PASS] " << name << std::endl; }
    else { ++g_fail; std::cout << "  [FAIL] " << name << (detail.empty() ? "" : " -> " + detail) << std::endl; }
}
static int eqCount(const ProjectData& d) {
    int n = 0; for (const EquipmentNode* p = d.equipmentHead; p; p = p->next) ++n; return n;
}
static EquipmentNode* at(const ProjectData& d, int index) {
    EquipmentNode* p = d.equipmentHead; while (p && index-- > 0) p = p->next; return p;
}
static void appendLoanNode(ProjectData& d, const std::string& id,
                           const std::string& returnedOn = "") {
    LoanNode* n = new LoanNode();
    n->value.equipmentId = id; n->value.borrowerCode = "U01";
    n->value.borrowedOn = "2026-12-01"; n->value.dueOn = "2026-12-05";
    n->value.returnedOn = returnedOn;
    if (!d.loanHead) d.loanHead = n;
    else { LoanNode* t = d.loanHead; while (t->next) t = t->next; t->next = n; }
}

int main() {
    std::cout << "===== 器材台账单元测试 =====" << std::endl;
    ProjectData data;
    Equipment a; a.id = "A01"; a.name = "便携投影仪"; a.category = "投影";
    Equipment b; b.id = "A02"; b.name = "无线麦克风"; b.category = "音频";
    Equipment c; c.id = "A03"; c.name = "相机三脚架"; c.category = "摄影";

    std::cout << "\n[1] 新增" << std::endl;
    check(addEquipment(data, a).error == Error::None, "新增 A01 成功");
    check(addEquipment(data, b).error == Error::None, "新增 A02 成功");
    Result r = addEquipment(data, c);
    check(r.error == Error::None && r.line == 0, "新增 A03 成功，line 为 0");
    check(eqCount(data) == 3 && at(data, 0)->value.id == "A01" && at(data, 2)->value.id == "A03", "尾插顺序 A01 A02 A03");
    check(at(data, 1)->next == at(data, 2) && at(data, 2)->next == nullptr, "链表指针正确");

    Equipment bad = a; bad.id = "a01";
    check(addEquipment(data, bad).error == Error::InvalidField, "小写编号 InvalidField");
    bad = a; bad.id = "-A01";
    check(addEquipment(data, bad).error == Error::InvalidField, "连字符开头 InvalidField");
    bad = a; bad.id = "ABCDEFGHIJKLMNOPQ";
    check(addEquipment(data, bad).error == Error::InvalidField, "17 位编号 InvalidField");
    bad = a; bad.id = "A01";
    check(addEquipment(data, bad).error == Error::DuplicateId, "重复编号 DuplicateId");
    bad = a; bad.name = "";
    check(addEquipment(data, bad).error == Error::InvalidField, "空名称 InvalidField");
    bad = a; bad.name = "投影|仪";
    check(addEquipment(data, bad).error == Error::InvalidField, "名称含竖线 InvalidField");
    bad = a; bad.category = "投\t影";
    check(addEquipment(data, bad).error == Error::InvalidField, "类别含 Tab InvalidField");
    bad = a; bad.name = " 投影仪";
    check(addEquipment(data, bad).error == Error::InvalidField, "名称前导空格 InvalidField");
    check(eqCount(data) == 3, "失败的新增不改变链表长度");

    std::cout << "\n[2] 修改" << std::endl;
    r = updateEquipment(data, "A02", "无线麦克风二代", "音频设备");
    check(r.error == Error::None && at(data, 1)->value.name == "无线麦克风二代"
              && at(data, 1)->value.category == "音频设备", "修改名称与类别");
    check(at(data, 1)->value.id == "A02", "编号不变");
    check(updateEquipment(data, "A99", "x", "y").error == Error::EquipmentNotFound, "不存在的器材 EquipmentNotFound");
    check(updateEquipment(data, "A02", "", "y").error == Error::InvalidField, "空名称 InvalidField");
    check(updateEquipment(data, "A02", "x", "y|z").error == Error::InvalidField, "类别含竖线 InvalidField");
    check(at(data, 1)->value.name == "无线麦克风二代", "失败的修改不改动字段");

    std::cout << "\n[3] 删除" << std::endl;
    check(removeEquipment(data, "A02").error == Error::None, "删除中间结点 A02");
    check(eqCount(data) == 2 && at(data, 0)->value.id == "A01" && at(data, 1)->value.id == "A03"
              && at(data, 0)->next == at(data, 1), "删除中间结点后链表相连");
    check(removeEquipment(data, "A03").error == Error::None && eqCount(data) == 1
              && at(data, 0)->next == nullptr, "删除尾结点");
    check(removeEquipment(data, "A99").error == Error::EquipmentNotFound, "删除不存在的器材 EquipmentNotFound");
    check(removeEquipment(data, "a01").error == Error::InvalidField, "删除编号非法 InvalidField");
    check(addEquipment(data, b).error == Error::None, "重新加入 A02");
    appendLoanNode(data, "A02");
    r = removeEquipment(data, "A02");
    check(r.error == Error::HasLoanHistory, "有借用记录的器材 HasLoanHistory");
    check(eqCount(data) == 2 && at(data, 1)->value.id == "A02", "被拒绝的删除不改变链表");
    check(removeEquipment(data, "A01").error == Error::None && eqCount(data) == 1
              && at(data, 0)->value.id == "A02", "删除头结点");

    clear(data);
    check(data.equipmentHead == nullptr && data.loanHead == nullptr, "clear 后两条链表为空");

    std::cout << "\n[4] 空链表与唯一结点" << std::endl;
    {
        ProjectData empty;
        check(updateEquipment(empty, "A01", "投影仪", "投影").error == Error::EquipmentNotFound,
              "空链表修改 -> EquipmentNotFound");
        check(removeEquipment(empty, "A01").error == Error::EquipmentNotFound,
              "空链表删除 -> EquipmentNotFound");
        check(addEquipment(empty, a).error == Error::None, "空链表新增第一件器材");
        check(removeEquipment(empty, "A01").error == Error::None && eqCount(empty) == 0
                  && empty.equipmentHead == nullptr, "删除唯一结点后链表为空");
        clear(empty);
    }

    std::cout << "\n[5] 编号与字段边界" << std::endl;
    {
        ProjectData edge;
        Equipment maxId;
        maxId.id = "ABCDEFGHIJKLMNOP";
        maxId.name = "边界器材";
        maxId.category = "投影";
        check(addEquipment(edge, maxId).error == Error::None, "16 位编号可新增");
        check(removeEquipment(edge, maxId.id).error == Error::None && eqCount(edge) == 0,
              "16 位编号可删除");

        Equipment badCategory = a;
        badCategory.category = "";
        check(addEquipment(edge, badCategory).error == Error::InvalidField,
              "空类别 InvalidField");

        Equipment digitFirst;
        digitFirst.id = "1-A";
        digitFirst.name = "数字开头编号";
        digitFirst.category = "测试";
        check(addEquipment(edge, digitFirst).error == Error::None,
              "数字开头且含连字符的编号合法");
        clear(edge);
    }

    std::cout << "\n[6] 已归还历史会阻止删除" << std::endl;
    {
        ProjectData historyData;
        check(addEquipment(historyData, a).error == Error::None, "新增 A01");
        check(addEquipment(historyData, b).error == Error::None, "新增 A02");
        appendLoanNode(historyData, "A02", "2026-12-04");
        check(removeEquipment(historyData, "A02").error == Error::HasLoanHistory,
              "已有归还日期的历史记录也不能删除器材");
        check(removeEquipment(historyData, "A01").error == Error::None,
              "没有历史记录的器材仍可删除");
        clear(historyData);
    }

    std::cout << "\n===== 测试结束：通过 " << g_pass << " 项，失败 " << g_fail << " 项 =====" << std::endl;
    return g_fail == 0 ? 0 : 1;
}
