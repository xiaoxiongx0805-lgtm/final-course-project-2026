#include "equipment/project_api.hpp"

#include <iostream>
#include <string>
#include <vector>

/* test_reports.cpp —— 查询、排序、分类统计单元测试 */
using namespace equipment;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& name, const std::string& detail = "") {
    if (ok) { ++g_pass; std::cout << "  [PASS] " << name << std::endl; }
    else { ++g_fail; std::cout << "  [FAIL] " << name << (detail.empty() ? "" : " -> " + detail) << std::endl; }
}
static void addEq(ProjectData& d, const std::string& id, const std::string& name, const std::string& cat) {
    EquipmentNode* n = new EquipmentNode(); n->value = Equipment{id, name, cat};
    if (!d.equipmentHead) d.equipmentHead = n;
    else { EquipmentNode* t = d.equipmentHead; while (t->next) t = t->next; t->next = n; }
}
static void addLoan(ProjectData& d, const std::string& id, const std::string& borrower,
                    const std::string& borrowed, const std::string& due, const std::string& returned) {
    LoanNode* n = new LoanNode(); n->value = Loan{id, borrower, borrowed, due, returned};
    if (!d.loanHead) d.loanHead = n;
    else { LoanNode* t = d.loanHead; while (t->next) t = t->next; t->next = n; }
}
static std::string ids(const std::vector<EquipmentRow>& rows) {
    std::string s; for (std::size_t i = 0; i < rows.size(); ++i) { if (i) s += ","; s += rows[i].item.id; } return s;
}
static const CategoryCount* findCategory(const std::vector<CategoryCount>& counts, const std::string& category) {
    for (std::size_t i = 0; i < counts.size(); ++i) {
        if (counts[i].category == category) return &counts[i];
    }
    return nullptr;
}

int main() {
    std::cout << "===== 查询、排序、统计单元测试 =====" << std::endl;
    ProjectData d;
    addEq(d, "A01", "便携投影仪", "投影");
    addEq(d, "A02", "无线麦克风", "音频");
    addEq(d, "A03", "相机三脚架", "摄影");
    addEq(d, "A04", "补光灯", "摄影");
    addEq(d, "A05", "领夹麦克风", "音频");
    addLoan(d, "A02", "U01", "2026-12-01", "2026-12-05", "");
    addLoan(d, "A03", "U02", "2026-12-03", "2026-12-10", "");
    addLoan(d, "A04", "U03", "2026-12-01", "2026-12-04", "2026-12-04");
    const std::string asOf = "2026-12-06";

    std::cout << "\n[1] 查询与状态推导" << std::endl;
    std::vector<EquipmentRow> rows;
    Result r = queryEquipment(d, "", StatusFilter::All, asOf, rows);
    check(r.error == Error::None && ids(rows) == "A01,A02,A03,A04,A05", "空关键字按链表顺序返回全部", ids(rows));
    check(rows.size() == 5 && rows[0].status == Status::Available && rows[0].dueOn.empty(), "A01 在库且无应还日期");
    check(rows.size() == 5 && rows[1].status == Status::Overdue && rows[1].dueOn == "2026-12-05", "A02 已逾期（应还 12-05 < 12-06）");
    check(rows.size() == 5 && rows[2].status == Status::Borrowed && rows[2].dueOn == "2026-12-10", "A03 借出中");
    check(rows.size() == 5 && rows[3].status == Status::Available && rows[3].dueOn.empty(), "A04 已归还，回到在库");

    r = queryEquipment(d, "", StatusFilter::Overdue, asOf, rows);
    check(ids(rows) == "A02", "逾期筛选只含 A02", ids(rows));
    r = queryEquipment(d, "", StatusFilter::Borrowed, asOf, rows);
    check(ids(rows) == "A03", "借出中筛选不含逾期项，只含 A03", ids(rows));
    r = queryEquipment(d, "", StatusFilter::Available, asOf, rows);
    check(ids(rows) == "A01,A04,A05", "在库筛选 A01,A04,A05", ids(rows));

    r = queryEquipment(d, "", StatusFilter::Overdue, "2026-12-05", rows);
    check(ids(rows).empty() && r.error == Error::None, "到期当天不算逾期：12-05 查询无逾期", ids(rows));
    r = queryEquipment(d, "", StatusFilter::Overdue, "2026-12-10", rows);
    check(ids(rows) == "A02", "12-10 时 A03 到期当天仍不算逾期", ids(rows));
    r = queryEquipment(d, "", StatusFilter::Overdue, "2026-12-11", rows);
    check(ids(rows) == "A02,A03", "12-11 时 A03 也计入逾期", ids(rows));

    std::cout << "\n[2] 关键字匹配" << std::endl;
    r = queryEquipment(d, "投影", StatusFilter::All, asOf, rows);
    check(ids(rows) == "A01", "按名称子串匹配（投影）", ids(rows));
    r = queryEquipment(d, "麦克风", StatusFilter::All, asOf, rows);
    check(ids(rows) == "A02,A05", "按名称子串匹配（麦克风）", ids(rows));
    r = queryEquipment(d, "A0", StatusFilter::All, asOf, rows);
    check(rows.size() == 5, "按编号前缀 A0 匹配 5 件");
    r = queryEquipment(d, "a0", StatusFilter::All, asOf, rows);
    check(rows.empty() && r.error == Error::None, "区分大小写：a0 无匹配且返回成功", ids(rows));
    r = queryEquipment(d, "摄影", StatusFilter::All, asOf, rows);
    check(rows.empty(), "不按类别匹配：无匹配（摄影是类别）", ids(rows));
    r = queryEquipment(d, "A03", StatusFilter::Available, asOf, rows);
    check(rows.empty(), "关键字与筛选叠加：A03 + 在库 无结果");

    std::cout << "\n[3] 查询的输出向量与错误" << std::endl;
    rows.assign(3, EquipmentRow());
    r = queryEquipment(d, "", StatusFilter::All, "2026-13-01", rows);
    check(r.error == Error::InvalidDate && rows.size() == 3, "日期非法 -> InvalidDate 且保留 rows", std::to_string((int)r.error));
    r = queryEquipment(d, "", StatusFilter::Overdue, "", rows);
    check(r.error == Error::InvalidDate && rows.size() == 3, "逾期筛选缺查询日期 -> InvalidDate 且保留 rows");
    r = queryEquipment(d, "", StatusFilter::All, "", rows);
    check(r.error == Error::None && rows.size() == 5, "全部筛选可不传查询日期");
    check(rows.size() == 5 && rows[1].status == Status::Borrowed, "无查询日期时有未归还记录的按借出中展示");
    r = queryEquipment(d, "NOPE", StatusFilter::All, asOf, rows);
    check(r.error == Error::None && rows.empty(), "无匹配返回成功且 rows 被清空");
    clear(d);

    std::cout << "\n[4] 排序与稳定性" << std::endl;
    ProjectData s;
    addEq(s, "B02", "麦克风", "音频");
    addEq(s, "B01", "投影仪", "投影");
    addEq(s, "B03", "音箱", "音频");
    sortEquipment(s, SortKey::Id, SortOrder::Ascending);
    check(s.equipmentHead->value.id == "B01" && s.equipmentHead->next->value.id == "B02"
              && s.equipmentHead->next->next->value.id == "B03", "按编号升序");
    sortEquipment(s, SortKey::Id, SortOrder::Descending);
    check(s.equipmentHead->value.id == "B03" && s.equipmentHead->next->value.id == "B02"
              && s.equipmentHead->next->next->value.id == "B01", "按编号降序");
    ProjectData s2;
    addEq(s2, "B02", "麦克风", "音频");
    addEq(s2, "B01", "投影仪", "投影");
    addEq(s2, "B03", "音箱", "音频");
    sortEquipment(s2, SortKey::Category, SortOrder::Ascending);
    check(s2.equipmentHead->value.id == "B01" && s2.equipmentHead->next->value.id == "B02"
              && s2.equipmentHead->next->next->value.id == "B03", "按类别升序，同类保持原相对顺序 B02 在 B03 前");
    clear(s2);
    ProjectData s3;
    addEq(s3, "B02", "麦克风", "音频");
    addEq(s3, "B01", "投影仪", "投影");
    addEq(s3, "B03", "音箱", "音频");
    sortEquipment(s3, SortKey::Category, SortOrder::Descending);
    check(s3.equipmentHead->value.id == "B02" && s3.equipmentHead->next->value.id == "B03"
              && s3.equipmentHead->next->next->value.id == "B01", "按类别降序，同类仍保持原相对顺序");
    clear(s3);
    sortEquipment(s, SortKey::Name, SortOrder::Ascending);
    check(s.equipmentHead->value.name == "投影仪" && s.equipmentHead->next->value.name == "音箱"
              && s.equipmentHead->next->next->value.name == "麦克风", "按名称升序（按字符串字节序）");
    check(s.equipmentHead->next->next->next == nullptr, "排序后链表长度不变");
    clear(s);

    std::cout << "\n[5] 分类统计" << std::endl;
    ProjectData c;
    addEq(c, "A01", "便携投影仪", "投影");
    addEq(c, "A02", "无线麦克风", "音频");
    addEq(c, "A03", "相机三脚架", "摄影");
    addEq(c, "A04", "补光灯", "摄影");
    addEq(c, "A05", "领夹麦克风", "音频");
    addLoan(c, "A02", "U01", "2026-12-01", "2026-12-05", "");
    addLoan(c, "A03", "U02", "2026-12-03", "2026-12-10", "");
    addLoan(c, "A04", "U03", "2026-12-01", "2026-12-04", "2026-12-04");
    std::vector<CategoryCount> counts;
    r = countByCategory(c, asOf, counts);
    check(r.error == Error::None && counts.size() == 3, "三个类别各一行");
    bool sorted = true;
    for (std::size_t i = 1; i < counts.size(); ++i) if (counts[i - 1].category > counts[i].category) sorted = false;
    check(sorted, "类别按字符串升序");
    const CategoryCount* projection = findCategory(counts, "投影");
    check(projection != nullptr, "统计结果包含投影类别");
    if (projection != nullptr) {
        check(projection->available == 1 && projection->borrowed == 0 && projection->overdue == 0,
              "投影：在库 1");
    }
    const CategoryCount* audio = findCategory(counts, "音频");
    check(audio != nullptr, "统计结果包含音频类别");
    if (audio != nullptr) {
        check(audio->available == 1 && audio->borrowed == 0 && audio->overdue == 1,
              "音频：在库 1 逾期 1");
    }
    const CategoryCount* photo = findCategory(counts, "摄影");
    check(photo != nullptr, "统计结果包含摄影类别");
    if (photo != nullptr) {
        check(photo->available == 1 && photo->borrowed == 1 && photo->overdue == 0,
              "摄影：在库 1 借出中 1");
    }
    r = countByCategory(c, "2026-12-05", counts);
    check(r.error == Error::None, "12-05 统计成功");
    const CategoryCount* audioOnDue = findCategory(counts, "音频");
    check(audioOnDue != nullptr, "12-05 统计结果包含音频类别");
    if (audioOnDue != nullptr) {
        check(audioOnDue->borrowed == 1 && audioOnDue->overdue == 0,
              "12-05 时音频：借出中 1 逾期 0（到期当天）");
    }
    counts.assign(2, CategoryCount());
    r = countByCategory(c, "bad", counts);
    check(r.error == Error::InvalidDate && counts.size() == 2, "日期非法 -> InvalidDate 且保留 counts");
    clear(c);

    std::cout << "\n[6] 排序边界与同名稳定性" << std::endl;
    ProjectData emptyData;
    sortEquipment(emptyData, SortKey::Id, SortOrder::Ascending);
    check(emptyData.equipmentHead == nullptr, "空链表排序后头指针仍为空");

    ProjectData single;
    addEq(single, "S01", "同名", "类别");
    sortEquipment(single, SortKey::Name, SortOrder::Descending);
    check(single.equipmentHead != nullptr && single.equipmentHead->next == nullptr
              && single.equipmentHead->value.id == "S01", "单节点排序后不变");
    clear(single);

    ProjectData sameName;
    addEq(sameName, "N02", "同名", "甲");
    addEq(sameName, "N01", "不同", "乙");
    addEq(sameName, "N03", "同名", "丙");
    sortEquipment(sameName, SortKey::Name, SortOrder::Ascending);
    check(sameName.equipmentHead->value.id == "N01"
              && sameName.equipmentHead->next->value.id == "N02"
              && sameName.equipmentHead->next->next->value.id == "N03",
          "同名器材按名称升序保持原相对顺序 N02 在 N03 前");
    sortEquipment(sameName, SortKey::Name, SortOrder::Descending);
    check(sameName.equipmentHead->value.id == "N02"
              && sameName.equipmentHead->next->value.id == "N03"
              && sameName.equipmentHead->next->next->value.id == "N01",
          "同名器材按名称降序仍保持原相对顺序");
    clear(sameName);

    std::cout << "\n[7] 空统计与多条借用记录" << std::endl;
    ProjectData none;
    std::vector<CategoryCount> emptyCounts;
    r = countByCategory(none, asOf, emptyCounts);
    check(r.error == Error::None && emptyCounts.empty(), "空器材链表分类统计返回空结果");
    clear(none);

    ProjectData multi;
    addEq(multi, "M01", "投影仪", "投影");
    addLoan(multi, "M01", "U01", "2026-11-01", "2026-11-05", "2026-11-04");
    addLoan(multi, "M01", "U02", "2026-12-01", "2026-12-05", "");
    r = queryEquipment(multi, "", StatusFilter::All, "2026-12-06", rows);
    check(r.error == Error::None && rows.size() == 1 && rows[0].status == Status::Overdue
              && rows[0].dueOn == "2026-12-05",
          "已有归还历史时，当前状态取未归还记录");
    r = queryEquipment(multi, "", StatusFilter::Overdue, "2026-12-05", rows);
    check(r.error == Error::None && rows.empty(), "多条借用记录时到期当天仍不算逾期");
    r = queryEquipment(multi, "", StatusFilter::Overdue, "2026-12-06", rows);
    check(r.error == Error::None && rows.size() == 1 && rows[0].item.id == "M01",
          "多条借用记录时次日计入逾期");
    clear(multi);

    std::cout << "\n[8] 排序后查询顺序" << std::endl;
    ProjectData ordered;
    addEq(ordered, "O02", "麦克风", "音频");
    addEq(ordered, "O01", "投影仪", "投影");
    addLoan(ordered, "O02", "U01", "2026-12-01", "2026-12-05", "");
    addLoan(ordered, "O01", "U02", "2026-12-01", "2026-12-04", "");
    sortEquipment(ordered, SortKey::Id, SortOrder::Descending);
    r = queryEquipment(ordered, "", StatusFilter::Overdue, asOf, rows);
    check(r.error == Error::None && ids(rows) == "O02,O01",
          "排序后逾期结果按当前器材链表顺序返回", ids(rows));
    clear(ordered);

    std::cout << "\n===== 测试结束：通过 " << g_pass << " 项，失败 " << g_fail << " 项 =====" << std::endl;
    return g_fail == 0 ? 0 : 1;
}
