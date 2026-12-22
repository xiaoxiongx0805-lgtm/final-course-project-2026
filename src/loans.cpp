#include "equipment/project_api.hpp"

#include <cstddef>

namespace equipment {
namespace {

bool isUpperOrDigit(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

/* 器材编号：1–16 位，首字符为大写字母或数字，其余为大写字母、数字或连字符 */
bool isValidEquipmentId(const std::string& id) {
    if (id.empty() || id.size() > 16) {
        return false;
    }
    if (!isUpperOrDigit(id[0])) {
        return false;
    }
    for (std::size_t i = 1; i < id.size(); ++i) {
        if (!isUpperOrDigit(id[i]) && id[i] != '-') {
            return false;
        }
    }
    return true;
}

/* 字段内不得含竖线、Tab、换行、回车或其他控制字符 */
bool hasForbiddenChar(const std::string& value) {
    for (std::size_t i = 0; i < value.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(value[i]);
        if (c == '|' || c < 0x20 || c == 0x7F) {
            return true;
        }
    }
    return false;
}

/* 借用人代号：必填，不含竖线和控制字符；首尾空白应由调用方去掉后再传入 */
bool isValidBorrowerCode(const std::string& code) {
    if (code.empty() || hasForbiddenChar(code)) {
        return false;
    }
    return code.front() != ' ' && code.back() != ' ';
}

EquipmentNode* findEquipment(ProjectData& data, const std::string& id) {
    for (EquipmentNode* node = data.equipmentHead; node != nullptr; node = node->next) {
        if (node->value.id == id) {
            return node;
        }
    }
    return nullptr;
}

const EquipmentNode* findEquipment(const ProjectData& data, const std::string& id) {
    for (const EquipmentNode* node = data.equipmentHead; node != nullptr; node = node->next) {
        if (node->value.id == id) {
            return node;
        }
    }
    return nullptr;
}

/* 当前未归还记录：同一器材最多一条，是“重复借出/重复归还”判断的依据 */
LoanNode* findActiveLoan(ProjectData& data, const std::string& id) {
    for (LoanNode* node = data.loanHead; node != nullptr; node = node->next) {
        if (node->value.equipmentId == id && node->value.returnedOn.empty()) {
            return node;
        }
    }
    return nullptr;
}

/* 尾插：借用记录按发生顺序排列，历史查询无需再排序 */
void appendLoanNode(ProjectData& data, LoanNode* node) {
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

}  // namespace

/* 借出：校验字段与日期 -> 查器材 -> 查是否已有未归还记录 -> 尾插未归还记录 */
Result borrowEquipment(ProjectData& data, const std::string& id,
                       const std::string& borrowerCode,
                       const std::string& borrowedOn, const std::string& dueOn) {
    Result result;
    if (!isValidEquipmentId(id)) {
        result.error = Error::InvalidField;
        return result;
    }
    if (!isValidBorrowerCode(borrowerCode)) {
        result.error = Error::InvalidField;
        return result;
    }
    if (!isValidDate(borrowedOn) || !isValidDate(dueOn)) {
        result.error = Error::InvalidDate;
        return result;
    }
    if (dueOn < borrowedOn) {
        result.error = Error::InvalidDate;
        return result;
    }
    if (findEquipment(data, id) == nullptr) {
        result.error = Error::EquipmentNotFound;
        return result;
    }
    if (findActiveLoan(data, id) != nullptr) {
        result.error = Error::AlreadyBorrowed;
        return result;
    }

    LoanNode* node = new LoanNode();
    node->value.equipmentId = id;
    node->value.borrowerCode = borrowerCode;
    node->value.borrowedOn = borrowedOn;
    node->value.dueOn = dueOn;
    node->value.returnedOn.clear();
    appendLoanNode(data, node);
    return result;
}

/* 归还：填写当前未归还记录的归还日期；没有未归还记录（含重复归还）返回 NotBorrowed */
Result returnEquipment(ProjectData& data, const std::string& id,
                       const std::string& returnedOn) {
    Result result;
    if (!isValidEquipmentId(id)) {
        result.error = Error::InvalidField;
        return result;
    }
    if (!isValidDate(returnedOn)) {
        result.error = Error::InvalidDate;
        return result;
    }
    if (findEquipment(data, id) == nullptr) {
        result.error = Error::EquipmentNotFound;
        return result;
    }
    LoanNode* active = findActiveLoan(data, id);
    if (active == nullptr) {
        result.error = Error::NotBorrowed;
        return result;
    }
    if (returnedOn < active->value.borrowedOn) {
        result.error = Error::InvalidDate;
        return result;
    }
    active->value.returnedOn = returnedOn;
    return result;
}

/* 历史：按借用链表顺序返回该器材的全部记录（含当前未归还的一条）；
 * 器材存在但无历史时返回成功并把 rows 置空；校验失败时保留 rows 原内容 */
Result getLoanHistory(const ProjectData& data, const std::string& id,
                      std::vector<Loan>& rows) {
    Result result;
    if (!isValidEquipmentId(id)) {
        result.error = Error::InvalidField;
        return result;
    }
    if (findEquipment(data, id) == nullptr) {
        result.error = Error::EquipmentNotFound;
        return result;
    }
    rows.clear();
    for (const LoanNode* node = data.loanHead; node != nullptr; node = node->next) {
        if (node->value.equipmentId == id) {
            rows.push_back(node->value);
        }
    }
    return result;
}

}  // namespace equipment
