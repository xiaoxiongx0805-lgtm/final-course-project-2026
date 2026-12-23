#include "equipment/project_api.hpp"
#include "internal.hpp"

#include <cstddef>

namespace equipment {
namespace {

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
    if (!detail::isValidEquipmentId(id)) {
        result.error = Error::InvalidField;
        return result;
    }
    if (!detail::isValidTextField(borrowerCode)) {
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
    if (detail::findEquipment(data, id) == nullptr) {
        result.error = Error::EquipmentNotFound;
        return result;
    }
    if (detail::findActiveLoan(data, id) != nullptr) {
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
    if (!detail::isValidEquipmentId(id)) {
        result.error = Error::InvalidField;
        return result;
    }
    if (!isValidDate(returnedOn)) {
        result.error = Error::InvalidDate;
        return result;
    }
    if (detail::findEquipment(data, id) == nullptr) {
        result.error = Error::EquipmentNotFound;
        return result;
    }
    LoanNode* active = detail::findActiveLoan(data, id);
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
    if (!detail::isValidEquipmentId(id)) {
        result.error = Error::InvalidField;
        return result;
    }
    if (detail::findEquipment(data, id) == nullptr) {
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
