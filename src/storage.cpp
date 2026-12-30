#include "equipment/project_api.hpp"
#include "internal.hpp"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace equipment {
namespace {

const char* const kVersionLine = "EQUIPMENT_LOAN_V1";
const char* const kEquipmentSection = "[EQUIPMENT]";
const char* const kLoanSection = "[LOANS]";

/* 按 '|' 拆分，保留空字段（未归还行末尾的 '|' 会拆出空串） */
std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '|') {
            fields.push_back(current);
            current.clear();
        } else {
            current += line[i];
        }
    }
    fields.push_back(current);
    return fields;
}

void appendEquipment(ProjectData& data, const Equipment& item) {
    EquipmentNode* node = new EquipmentNode();
    node->value = item;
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

void appendLoan(ProjectData& data, const Loan& loan) {
    LoanNode* node = new LoanNode();
    node->value = loan;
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

/* 器材行：id|name|category，固定 3 列 */
bool parseEquipmentRow(const std::string& line, Equipment& out) {
    const std::vector<std::string> f = splitFields(line);
    if (f.size() != 3) {
        return false;
    }
    if (!detail::isValidEquipmentId(f[0])
        || !detail::isValidTextField(f[1])
        || !detail::isValidTextField(f[2])) {
        return false;
    }
    out.id = f[0];
    out.name = f[1];
    out.category = f[2];
    return true;
}

/* 借用行：equipmentId|borrowerCode|borrowedOn|dueOn|returnedOn，固定 5 列；
 * returnedOn 为空表示未归还 */
bool parseLoanRow(const std::string& line, Loan& out) {
    const std::vector<std::string> f = splitFields(line);
    if (f.size() != 5) {
        return false;
    }
    if (!detail::isValidEquipmentId(f[0])
        || !detail::isValidTextField(f[1])
        || !isValidDate(f[2])
        || !isValidDate(f[3])) {
        return false;
    }
    if (f[3] < f[2]) {
        return false;
    }
    if (!f[4].empty() && (!isValidDate(f[4]) || f[4] < f[2])) {
        return false;
    }
    out.equipmentId = f[0];
    out.borrowerCode = f[1];
    out.borrowedOn = f[2];
    out.dueOn = f[3];
    out.returnedOn = f[4];
    return true;
}

Result formatError(unsigned int line) {
    Result result;
    result.error = Error::InvalidFileFormat;
    result.line = line;
    return result;
}

/* 目标文件替换：Windows 用 MoveFileExW 原子替换；其他平台用 rename */
bool replaceFile(const std::filesystem::path& temp, const std::filesystem::path& target) {
#ifdef _WIN32
    return MoveFileExW(temp.c_str(), target.c_str(),
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    std::error_code ec;
    std::filesystem::rename(temp, target, ec);
    return !ec;
#endif
}

}  // namespace

/* 加载：整个文件先读入临时 ProjectData 并完成校验，全部通过后才替换当前数据；
 * 失败时当前数据保持不变，line 为出错行号（从 1 开始） */
Result loadData(const std::filesystem::path& path, ProjectData& data) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        Result result;
        result.error = Error::FileOpenFailed;
        return result;
    }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
    }
    if (in.bad()) {
        Result result;
        result.error = Error::FileReadFailed;
        return result;
    }
    in.close();

    if (lines.empty()) {
        return formatError(1);
    }
    /* 允许文件开头的 UTF-8 BOM */
    if (lines[0].size() >= 3
        && static_cast<unsigned char>(lines[0][0]) == 0xEF
        && static_cast<unsigned char>(lines[0][1]) == 0xBB
        && static_cast<unsigned char>(lines[0][2]) == 0xBF) {
        lines[0].erase(0, 3);
    }
    if (lines[0] != kVersionLine) {
        return formatError(1);
    }

    ProjectData temp;
    std::size_t i = 1;
    while (i < lines.size() && lines[i].empty()) {
        ++i;
    }
    if (i >= lines.size() || lines[i] != kEquipmentSection) {
        clear(temp);
        return formatError(static_cast<unsigned int>(i + 1));
    }
    ++i;

    /* [EQUIPMENT] 区段 */
    while (i < lines.size() && lines[i] != kLoanSection) {
        const std::string& row = lines[i];
        if (row.empty()) {
            ++i;
            continue;
        }
        if (row == kEquipmentSection) {
            clear(temp);
            return formatError(static_cast<unsigned int>(i + 1));
        }
        Equipment item;
        if (!parseEquipmentRow(row, item)) {
            clear(temp);
            return formatError(static_cast<unsigned int>(i + 1));
        }
        if (detail::findEquipment(temp, item.id) != nullptr) {
            clear(temp);
            return formatError(static_cast<unsigned int>(i + 1));
        }
        appendEquipment(temp, item);
        ++i;
    }
    if (i >= lines.size()) {
        clear(temp);
        return formatError(static_cast<unsigned int>(lines.size() + 1));
    }
    ++i;

    /* [LOANS] 区段 */
    while (i < lines.size()) {
        const std::string& row = lines[i];
        if (row.empty()) {
            ++i;
            continue;
        }
        if (row == kEquipmentSection || row == kLoanSection || row == kVersionLine) {
            clear(temp);
            return formatError(static_cast<unsigned int>(i + 1));
        }
        Loan loan;
        if (!parseLoanRow(row, loan)
            || detail::findEquipment(temp, loan.equipmentId) == nullptr) {
            clear(temp);
            return formatError(static_cast<unsigned int>(i + 1));
        }
        if (loan.returnedOn.empty()
            && detail::findActiveLoan(temp, loan.equipmentId) != nullptr) {
            clear(temp);
            return formatError(static_cast<unsigned int>(i + 1));
        }
        appendLoan(temp, loan);
        ++i;
    }

    clear(data);
    data.equipmentHead = temp.equipmentHead;
    data.loanHead = temp.loanHead;
    return Result();
}

/* 保存：先写同目录临时文件，写入和关闭成功后再替换目标文件；
 * 任一步失败都保留原数据文件并返回 FileWriteFailed */
Result saveData(const std::filesystem::path& path, const ProjectData& data) {
    Result result;
    namespace fs = std::filesystem;
    // C++17 的 ofstream 不能独占创建文件。先独占创建同一文件系统上的目录，
    // 碰到已有目录或文件就换名，绝不打开或清理别人的暂存内容。
    fs::path stage;
    std::error_code ec;
    for (int i = 0; i < 64; ++i) {
        const auto candidate = path.parent_path() / (".equipment-stage-" + std::to_string(i));
        if (candidate == path) {
            continue;
        }
        if (fs::create_directory(candidate, ec)) {
            stage = candidate;
            break;
        }
        if (ec && ec != std::errc::file_exists) {
            break;
        }
    }
    if (stage.empty()) {
        result.error = Error::FileWriteFailed;
        return result;
    }

    const auto temp = stage / "ledger.tmp";
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    if (out.is_open()) {
        out << kVersionLine << '\n';
        out << kEquipmentSection << '\n';
        for (const EquipmentNode* node = data.equipmentHead; node != nullptr; node = node->next) {
            out << node->value.id << '|' << node->value.name << '|' << node->value.category << '\n';
        }
        out << kLoanSection << '\n';
        for (const LoanNode* node = data.loanHead; node != nullptr; node = node->next) {
            out << node->value.equipmentId << '|' << node->value.borrowerCode << '|'
                << node->value.borrowedOn << '|' << node->value.dueOn << '|'
                << node->value.returnedOn << '\n';
        }
        out.flush();
        out.close();
    }

    // close 也可能报告延迟写入错误。失败时不得替换原件。
    if (!out || !replaceFile(temp, path)) {
        result.error = Error::FileWriteFailed;
        fs::remove(temp, ec);
    }
    fs::remove(stage, ec);
    return result;
}

}  // namespace equipment
