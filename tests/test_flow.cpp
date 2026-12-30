#include "equipment/project_api.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

/* test_flow.cpp —— 按《xiaoxiongxiong.md》完整流程演示的集成测试：加载 → 借出 → 逾期 → 归还 → 保存 → 重载 → 历史 */
using namespace equipment;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& name, const std::string& detail = "") {
    if (ok) { ++g_pass; std::cout << "  [PASS] " << name << std::endl; }
    else { ++g_fail; std::cout << "  [FAIL] " << name << (detail.empty() ? "" : " -> " + detail) << std::endl; }
}
static std::string ids(const std::vector<EquipmentRow>& rows) {
    std::string s; for (std::size_t i = 0; i < rows.size(); ++i) { if (i) s += ","; s += rows[i].item.id; } return s;
}

int main() {
    std::cout << "===== 全流程集成测试 =====" << std::endl;
    ProjectData data;
    Result r = loadData("data/sample-v1.txt", data);
    check(r.error == Error::None, "1. 加载样例文件 data/sample-v1.txt");

    std::vector<EquipmentRow> rows;
    r = queryEquipment(data, "A01", StatusFilter::Available, "2026-12-06", rows);
    check(r.error == Error::None && ids(rows) == "A01", "2. 查询在库器材 A01");

    r = borrowEquipment(data, "A01", "U01", "2026-12-01", "2026-12-05");
    check(r.error == Error::None, "3. 管理登记 A01 借出（12-01 借，应还 12-05）");
    r = queryEquipment(data, "A01", StatusFilter::Borrowed, "2026-12-05", rows);
    check(ids(rows) == "A01" && rows[0].dueOn == "2026-12-05", "4. asOf=12-05 时 A01 借出中（到期当天不算逾期）");
    r = queryEquipment(data, "", StatusFilter::Overdue, "2026-12-05", rows);
    check(ids(rows).find("A01") == std::string::npos, "5. asOf=12-05 逾期查询不含 A01", ids(rows));
    r = queryEquipment(data, "", StatusFilter::Overdue, "2026-12-06", rows);
    check(ids(rows) == "A01,A02", "6. asOf=12-06 逾期查询含 A01（及样例原有的 A02）", ids(rows));

    r = borrowEquipment(data, "A01", "U02", "2026-12-06", "2026-12-08");
    check(r.error == Error::AlreadyBorrowed, "7. 重复借出被拒");
    r = removeEquipment(data, "A01");
    check(r.error == Error::HasLoanHistory, "8. 借出中的器材删除被拒");
    r = returnEquipment(data, "A01", "2026-12-06");
    check(r.error == Error::None, "9. 12-06 登记归还 A01");
    r = returnEquipment(data, "A01", "2026-12-06");
    check(r.error == Error::NotBorrowed, "10. 重复归还被拒");
    r = queryEquipment(data, "A04", StatusFilter::Available, "2026-12-06", rows);
    check(ids(rows) == "A04", "11. 样例中已归还的 A04 仍在库");

    const std::filesystem::path saved = "tests/tmp_flow_saved.txt";
    if (std::filesystem::exists(saved)) {
        std::cerr << "测试文件已存在，拒绝覆盖：" << saved << std::endl;
        clear(data);
        return 1;
    }
    r = saveData(saved, data);
    check(r.error == Error::None, "12. 保存数据");

    ProjectData reloaded;
    r = loadData(saved, reloaded);
    check(r.error == Error::None, "13. 重启后重新加载保存的文件");
    r = queryEquipment(reloaded, "A01", StatusFilter::Available, "2026-12-06", rows);
    check(ids(rows) == "A01", "14. 重载后 A01 在库");
    std::vector<Loan> history;
    r = getLoanHistory(reloaded, "A01", history);
    check(r.error == Error::None && history.size() == 1, "15. 重载后 A01 历史 1 条");
    check(history.size() == 1 && history[0].borrowerCode == "U01" && history[0].borrowedOn == "2026-12-01"
              && history[0].dueOn == "2026-12-05" && history[0].returnedOn == "2026-12-06",
          "16. 历史包含借用人、借出日期、应还日期、归还日期");
    r = getLoanHistory(reloaded, "A04", history);
    check(r.error == Error::None && history.size() == 1 && history[0].returnedOn == "2026-12-04",
          "17. 样例原有的 A04 已归还历史还在");

    std::vector<CategoryCount> counts;
    r = countByCategory(reloaded, "2026-12-06", counts);
    check(r.error == Error::None && !counts.empty(), "18. 重载后可以统计");
    std::vector<Loan> none;
    r = getLoanHistory(reloaded, "A03", none);
    check(r.error == Error::None && none.size() == 1 && none[0].returnedOn.empty(), "19. A03 仍为借出中");

    r = returnEquipment(reloaded, "A01", "2026-12-08");
    check(r.error == Error::NotBorrowed, "20. 已归还的 A01 再次归还被拒");
    r = getLoanHistory(reloaded, "A01", history);
    check(r.error == Error::None && history.size() == 1 && history[0].returnedOn == "2026-12-06",
          "21. 重复归还后原归还日期不变");
    r = borrowEquipment(reloaded, "A01", "U07", "2026-12-07", "2026-12-10");
    check(r.error == Error::None, "22. A01 再次借出成功");
    r = returnEquipment(reloaded, "A01", "2026-12-09");
    check(r.error == Error::None, "23. 第二次归还成功");
    r = getLoanHistory(reloaded, "A01", history);
    check(r.error == Error::None && history.size() == 2, "24. 再次借出后历史共 2 条");
    check(history.size() == 2 && history[0].borrowerCode == "U01" && history[0].returnedOn == "2026-12-06"
              && history[1].borrowerCode == "U07" && history[1].borrowedOn == "2026-12-07"
              && history[1].dueOn == "2026-12-10" && history[1].returnedOn == "2026-12-09",
          "25. 两条历史按借出顺序保存，各自归还日期正确");
    r = saveData(saved, reloaded);
    check(r.error == Error::None, "26. 两次借还后再次保存");
    ProjectData twice;
    r = loadData(saved, twice);
    check(r.error == Error::None, "27. 再次重载成功");
    r = getLoanHistory(twice, "A01", history);
    check(r.error == Error::None && history.size() == 2 && history[1].borrowerCode == "U07"
              && history[1].returnedOn == "2026-12-09", "28. 重载后两次借用记录都还在");
    clear(twice);

    clear(data);
    clear(reloaded);
    std::error_code ec;
    std::filesystem::remove(saved, ec);
    std::cout << "\n===== 测试结束：通过 " << g_pass << " 项，失败 " << g_fail << " 项 =====" << std::endl;
    return g_fail == 0 ? 0 : 1;
}
