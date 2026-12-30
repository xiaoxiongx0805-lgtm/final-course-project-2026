#include "equipment/project_api.hpp"

#include <cstdio>
#include <ctime>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

using namespace equipment;

namespace {

bool g_eof = false;

std::string trimInput(const std::string& s) {
    std::size_t begin = 0;
    std::size_t end = s.size();
    while (begin < end && (s[begin] == ' ' || s[begin] == '\t')) {
        ++begin;
    }
    while (end > begin && (s[end - 1] == ' ' || s[end - 1] == '\t')) {
        --end;
    }
    return s.substr(begin, end - begin);
}

/* 读一行并去掉首尾空格与 Tab；遇到 EOF 置 g_eof */
std::string prompt(const std::string& text) {
    std::cout << text << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        g_eof = true;
        return std::string();
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return trimInput(line);
}

/* 读菜单编号；emptyValue 指定直接回车时的含义，默认 -1 表示无效输入 */
int promptChoice(const std::string& text, int emptyValue = -1) {
    const std::string value = prompt(text);
    if (value.empty()) {
        return g_eof ? -1 : emptyValue;
    }
    if (value.size() > 3) {
        return -1;
    }
    int choice = 0;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] < '0' || value[i] > '9') {
            return -1;
        }
        choice = choice * 10 + (value[i] - '0');
    }
    return choice;
}

std::string todayString() {
    std::time_t now = std::time(NULL);
    std::tm* local = std::localtime(&now);
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d",
                  local->tm_year + 1900, local->tm_mon + 1, local->tm_mday);
    return std::string(buffer);
}

/* 中文字符按两列宽计算，用于控制台表格对齐 */
int charWidth(unsigned int code) {
    if (code < 0x80) {
        return 1;
    }
    if (code >= 0x1100 && (code <= 0x115F || code == 0x2329 || code == 0x232A
        || (code >= 0x2E80 && code <= 0xA4CF && code != 0x303F)
        || (code >= 0xAC00 && code <= 0xD7A3)
        || (code >= 0xF900 && code <= 0xFAFF)
        || (code >= 0xFE30 && code <= 0xFE6F)
        || (code >= 0xFF00 && code <= 0xFF60)
        || (code >= 0xFFE0 && code <= 0xFFE6))) {
        return 2;
    }
    return 1;
}


/* 按显示宽度截断并补齐空格 */
std::string fit(const std::string& s, int width) {
    std::string out;
    int used = 0;
    std::size_t i = 0;
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        std::size_t len = 1;
        unsigned int code = c;
        if ((c & 0xF0) == 0xE0) {
            len = 3;
            code = ((c & 0x0F) << 12);
        } else if ((c & 0xE0) == 0xC0) {
            len = 2;
            code = ((c & 0x1F) << 6);
        } else if ((c & 0xF8) == 0xF0) {
            len = 4;
            code = ((c & 0x07) << 18);
        }
        for (std::size_t k = 1; k < len && i + k < s.size(); ++k) {
            code |= (static_cast<unsigned char>(s[i + k]) & 0x3F) << (6 * (len - k - 1));
        }
        int w = charWidth(code);
        if (used + w > width) {
            break;
        }
        out += s.substr(i, len);
        used += w;
        i += len;
    }
    while (used < width) {
        out += ' ';
        ++used;
    }
    return out + " ";
}

const char* statusText(Status status) {
    switch (status) {
        case Status::Available: return "在库";
        case Status::Borrowed: return "借出中";
        default: return "已逾期";
    }
}

std::string errorText(Error error, unsigned int line) {
    switch (error) {
        case Error::None: return "成功";
        case Error::InvalidField: return "输入不合法：请检查编号（1~16 位大写字母/数字/连字符）、名称、类别或借用人代号";
        case Error::InvalidDate: return "日期不合法，或日期先后顺序不对（应为 YYYY-MM-DD）";
        case Error::DuplicateId: return "编号已存在";
        case Error::EquipmentNotFound: return "器材不存在";
        case Error::AlreadyBorrowed: return "该器材已借出，不能重复借出";
        case Error::NotBorrowed: return "该器材当前没有未归还记录";
        case Error::HasLoanHistory: return "该器材有借用记录，不能删除";
        case Error::FileOpenFailed: return "文件打开失败";
        case Error::FileReadFailed: return "文件读取失败";
        case Error::InvalidFileFormat:
            return "文件格式错误，第 " + std::to_string(line) + " 行";
        case Error::FileWriteFailed: return "文件保存失败";
        default: return "未知错误";
    }
}

int countEquipment(const ProjectData& data) {
    int n = 0;
    for (const EquipmentNode* node = data.equipmentHead; node != nullptr; node = node->next) {
        ++n;
    }
    return n;
}

int countLoans(const ProjectData& data) {
    int n = 0;
    for (const LoanNode* node = data.loanHead; node != nullptr; node = node->next) {
        ++n;
    }
    return n;
}

void printRows(const std::vector<EquipmentRow>& rows) {
    std::cout << fit("编号", 18) << fit("名称", 20) << fit("类别", 12)
              << fit("状态", 10) << "应还日期" << std::endl;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const EquipmentRow& row = rows[i];
        std::cout << fit(row.item.id, 18) << fit(row.item.name, 20)
                  << fit(row.item.category, 12) << fit(statusText(row.status), 10)
                  << (row.dueOn.empty() ? "-" : row.dueOn) << std::endl;
    }
}

void showEquipment(const ProjectData& data, const std::string& asOf) {
    std::cout << "筛选：1 全部  2 在库  3 借出中  4 已逾期" << std::endl;
    const int choice = promptChoice("请选择筛选（回车=全部）：", 1);
    if (g_eof) {
        return;
    }
    StatusFilter filter = StatusFilter::All;
    if (choice == 2) {
        filter = StatusFilter::Available;
    } else if (choice == 3) {
        filter = StatusFilter::Borrowed;
    } else if (choice == 4) {
        filter = StatusFilter::Overdue;
    } else if (choice != 1) {
        std::cout << "筛选序号无效" << std::endl;
        return;
    }
    const std::string keyword = prompt("关键字（编号或名称，回车=不过滤）：");
    if (g_eof) {
        return;
    }
    std::vector<EquipmentRow> rows;
    const Result result = queryEquipment(data, keyword, filter, asOf, rows);
    if (result.error != Error::None) {
        std::cout << errorText(result.error, result.line) << std::endl;
        return;
    }
    if (rows.empty()) {
        std::cout << "未找到匹配器材" << std::endl;
        return;
    }
    printRows(rows);
    std::cout << "共 " << rows.size() << " 件（查询日期 " << asOf << "）" << std::endl;
}

void showHistory(const ProjectData& data) {
    const std::string id = prompt("器材编号：");
    if (g_eof) {
        return;
    }
    std::vector<Loan> rows;
    const Result result = getLoanHistory(data, id, rows);
    if (result.error != Error::None) {
        std::cout << errorText(result.error, result.line) << std::endl;
        return;
    }
    if (rows.empty()) {
        std::cout << "该器材暂无借用记录" << std::endl;
        return;
    }
    std::cout << fit("借用人", 12) << fit("借出日期", 14) << fit("应还日期", 14)
              << "归还日期" << std::endl;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        std::cout << fit(rows[i].borrowerCode, 12) << fit(rows[i].borrowedOn, 14)
                  << fit(rows[i].dueOn, 14)
                  << (rows[i].returnedOn.empty() ? "未归还" : rows[i].returnedOn) << std::endl;
    }
}

void showStatistics(const ProjectData& data, const std::string& asOf) {
    std::vector<CategoryCount> counts;
    const Result result = countByCategory(data, asOf, counts);
    if (result.error != Error::None) {
        std::cout << errorText(result.error, result.line) << std::endl;
        return;
    }
    std::cout << fit("类别", 14) << fit("在库", 8) << fit("借出中", 8)
              << fit("已逾期", 8) << "合计" << std::endl;
    unsigned int totalAvailable = 0;
    unsigned int totalBorrowed = 0;
    unsigned int totalOverdue = 0;
    for (std::size_t i = 0; i < counts.size(); ++i) {
        const CategoryCount& c = counts[i];
        totalAvailable += c.available;
        totalBorrowed += c.borrowed;
        totalOverdue += c.overdue;
        std::cout << fit(c.category, 14) << fit(std::to_string(c.available), 8)
                  << fit(std::to_string(c.borrowed), 8) << fit(std::to_string(c.overdue), 8)
                  << (c.available + c.borrowed + c.overdue) << std::endl;
    }
    std::cout << fit("合计", 14) << fit(std::to_string(totalAvailable), 8)
              << fit(std::to_string(totalBorrowed), 8) << fit(std::to_string(totalOverdue), 8)
              << (totalAvailable + totalBorrowed + totalOverdue)
              << "（查询日期 " << asOf << "）" << std::endl;
}

void printMenu(void) {
    std::cout << "\n===== 社团器材借还与逾期管理系统（控制台版）=====" << std::endl;
    std::cout << " 1 加载数据文件        2 查看器材台账" << std::endl;
    std::cout << " 3 新增器材            4 修改器材" << std::endl;
    std::cout << " 5 删除器材            6 借出" << std::endl;
    std::cout << " 7 归还                8 查看借用历史" << std::endl;
    std::cout << " 9 排序               10 分类统计" << std::endl;
    std::cout << "11 设置查询日期       12 保存数据" << std::endl;
    std::cout << " 0 退出" << std::endl;
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    ProjectData data;
    bool dirty = false;
    const std::string defaultPath = "data/sample-v1.txt";
    std::string dataPath;
    std::string asOf = todayString();

    if (argc > 1) {
        std::string initialPath = argv[1];
#ifdef _WIN32
        // 窄字符 argv 受系统代码页影响，中文路径从宽字符命令行读取。
        int count = 0;
        LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &count);
        if (args && count > 1) {
            initialPath = std::filesystem::path(args[1]).u8string();
        }
        LocalFree(args);
#endif
        const Result loaded = loadData(std::filesystem::u8path(initialPath), data);
        if (loaded.error != Error::None) {
            std::cout << "加载失败：" << errorText(loaded.error, loaded.line) << std::endl;
        } else {
            dataPath = initialPath;
            std::cout << "已加载 " << dataPath << "：器材 " << countEquipment(data)
                      << " 件，借用记录 " << countLoans(data) << " 条" << std::endl;
        }
    }
    std::cout << "当前数据文件：" << (dataPath.empty() ? "未加载" : dataPath) << "，查询日期：" << asOf << std::endl;
    std::cout << "提示：如需加载数据，请选择菜单 1（默认路径 " << (dataPath.empty() ? defaultPath : dataPath) << "）" << std::endl;

    while (!g_eof) {
        printMenu();
        const int choice = promptChoice("请选择功能：");
        if (g_eof) {
            break;
        }
        if (choice == 0) {
            if (!dirty || prompt("有未保存的修改。输入 Y 放弃修改并退出，其他输入返回菜单（12 保存）：") == "Y") {
                break;
            }
            continue;
        }
        if (dataPath.empty() && ((choice >= 3 && choice <= 7) || choice == 9)) {
            std::cout << "请先用菜单 1 加载数据文件" << std::endl;
            continue;
        }
        switch (choice) {
            case 1: {
                const std::string& current = dataPath.empty() ? defaultPath : dataPath;
                std::string path = prompt("数据文件路径（回车=" + current + "）：");
                if (path.empty()) {
                    path = current;
                }
                if (g_eof) {
                    break;
                }
                bool invalidPath = path.find('\0') != std::string::npos;
#ifdef _WIN32
                invalidPath = invalidPath || MultiByteToWideChar(
                    CP_UTF8, MB_ERR_INVALID_CHARS, path.c_str(), -1, nullptr, 0) == 0;
#endif
                if (invalidPath) {
                    std::cout << "数据文件路径无效" << std::endl;
                    break;
                }
                // 先验证新文件。读失败或用户取消时，两条原链表都保留。
                ProjectData candidate;
                const Result loaded = loadData(std::filesystem::u8path(path), candidate);
                if (loaded.error != Error::None) {
                    std::cout << "加载失败：" << errorText(loaded.error, loaded.line)
                              << "（当前数据和保存路径保持不变）" << std::endl;
                } else {
                    if (dirty && prompt("有未保存的修改。输入 Y 放弃修改并加载，其他输入取消（12 保存）：") != "Y") {
                        clear(candidate);
                        std::cout << "已取消加载" << std::endl;
                        break;
                    }
                    std::swap(data.equipmentHead, candidate.equipmentHead);
                    std::swap(data.loanHead, candidate.loanHead);
                    clear(candidate);
                    dirty = false;
                    dataPath = path;
                    std::cout << "加载成功：器材 " << countEquipment(data) << " 件，借用记录 "
                              << countLoans(data) << " 条" << std::endl;
                }
                break;
            }
            case 2:
                showEquipment(data, asOf);
                break;
            case 3: {
                Equipment item;
                item.id = prompt("器材编号（如 A05）：");
                item.name = prompt("器材名称：");
                item.category = prompt("类别：");
                if (g_eof) {
                    break;
                }
                const Result result = addEquipment(data, item);
                if (result.error == Error::None) {
                    dirty = true;
                }
                std::cout << (result.error == Error::None ? "新增成功"
                                                          : "新增失败：" + errorText(result.error, result.line))
                          << std::endl;
                break;
            }
            case 4: {
                const std::string id = prompt("要修改的器材编号：");
                const std::string name = prompt("新名称：");
                const std::string category = prompt("新类别：");
                if (g_eof) {
                    break;
                }
                const Result result = updateEquipment(data, id, name, category);
                if (result.error == Error::None) {
                    dirty = true;
                }
                std::cout << (result.error == Error::None ? "修改成功"
                                                          : "修改失败：" + errorText(result.error, result.line))
                          << std::endl;
                break;
            }
            case 5: {
                const std::string id = prompt("要删除的器材编号：");
                if (g_eof) {
                    break;
                }
                const Result result = removeEquipment(data, id);
                if (result.error == Error::None) {
                    dirty = true;
                }
                std::cout << (result.error == Error::None ? "删除成功"
                                                          : "删除失败：" + errorText(result.error, result.line))
                          << std::endl;
                break;
            }
            case 6: {
                const std::string id = prompt("器材编号：");
                const std::string borrower = prompt("借用人代号（如 U01）：");
                const std::string borrowedOn = prompt("借出日期（YYYY-MM-DD）：");
                const std::string dueOn = prompt("应还日期（YYYY-MM-DD）：");
                if (g_eof) {
                    break;
                }
                const Result result = borrowEquipment(data, id, borrower, borrowedOn, dueOn);
                if (result.error == Error::None) {
                    dirty = true;
                }
                std::cout << (result.error == Error::None ? "借出成功"
                                                          : "借出失败：" + errorText(result.error, result.line))
                          << std::endl;
                break;
            }
            case 7: {
                const std::string id = prompt("器材编号：");
                const std::string returnedOn = prompt("归还日期（YYYY-MM-DD）：");
                if (g_eof) {
                    break;
                }
                const Result result = returnEquipment(data, id, returnedOn);
                if (result.error == Error::None) {
                    dirty = true;
                }
                std::cout << (result.error == Error::None ? "归还成功"
                                                          : "归还失败：" + errorText(result.error, result.line))
                          << std::endl;
                break;
            }
            case 8:
                showHistory(data);
                break;
            case 9: {
                std::cout << "排序字段：1 编号  2 名称  3 类别" << std::endl;
                const int key = promptChoice("请选择字段：");
                std::cout << "排序方向：1 升序  2 降序" << std::endl;
                const int order = promptChoice("请选择方向：");
                if (g_eof) {
                    break;
                }
                if (key < 1 || key > 3 || (order != 1 && order != 2)) {
                    std::cout << "排序参数无效" << std::endl;
                    break;
                }
                SortKey sortKey = SortKey::Id;
                if (key == 2) {
                    sortKey = SortKey::Name;
                } else if (key == 3) {
                    sortKey = SortKey::Category;
                }
                sortEquipment(data, sortKey, order == 1 ? SortOrder::Ascending : SortOrder::Descending);
                dirty = true;
                std::cout << "排序完成" << std::endl;
                break;
            }
            case 10:
                showStatistics(data, asOf);
                break;
            case 11: {
                const std::string value = prompt("查询日期（YYYY-MM-DD）：");
                if (g_eof) {
                    break;
                }
                if (!isValidDate(value)) {
                    std::cout << "日期不合法，仍使用 " << asOf << std::endl;
                } else {
                    asOf = value;
                    std::cout << "查询日期已设置为 " << asOf << std::endl;
                }
                break;
            }
            case 12: {
                if (dataPath.empty()) {
                    std::cout << "尚未加载数据文件，请先用菜单 1 加载后再保存" << std::endl;
                    break;
                }
                const Result result = saveData(std::filesystem::u8path(dataPath), data);
                if (result.error == Error::None) {
                    dirty = false;
                }
                std::cout << (result.error == Error::None ? "保存成功：" + dataPath
                                                          : "保存失败：" + errorText(result.error, result.line))
                          << std::endl;
                break;
            }
            default:
                std::cout << "无效选项，请重新选择" << std::endl;
                break;
        }
    }
    clear(data);
    return 0;
}
