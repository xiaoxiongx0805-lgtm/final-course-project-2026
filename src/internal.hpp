#ifndef EQUIPMENT_INTERNAL_HPP
#define EQUIPMENT_INTERNAL_HPP

#include "equipment/project_api.hpp"

#include <cstddef>

/* 模块内部共用的校验与查找，不对外暴露 */
namespace equipment {
namespace detail {

inline bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

inline bool isUpperOrDigit(char c) {
    return (c >= 'A' && c <= 'Z') || isDigitChar(c);
}

/* 器材编号：1–16 位，首字符为大写字母或数字，其余为大写字母、数字或连字符 */
inline bool isValidEquipmentId(const std::string& id) {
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
inline bool hasForbiddenChar(const std::string& value) {
    for (std::size_t i = 0; i < value.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(value[i]);
        if (c == '|' || c < 0x20 || c == 0x7F) {
            return true;
        }
    }
    return false;
}

/* 文本字段：非空、无禁用字符、无首尾空格（首尾空白由调用方去掉后传入） */
inline bool isValidTextField(const std::string& value) {
    if (value.empty() || hasForbiddenChar(value)) {
        return false;
    }
    return value.front() != ' ' && value.back() != ' ';
}

inline EquipmentNode* findEquipment(ProjectData& data, const std::string& id) {
    for (EquipmentNode* node = data.equipmentHead; node != nullptr; node = node->next) {
        if (node->value.id == id) {
            return node;
        }
    }
    return nullptr;
}

inline const EquipmentNode* findEquipment(const ProjectData& data, const std::string& id) {
    for (const EquipmentNode* node = data.equipmentHead; node != nullptr; node = node->next) {
        if (node->value.id == id) {
            return node;
        }
    }
    return nullptr;
}

/* 当前未归还记录：同一器材最多一条 */
inline LoanNode* findActiveLoan(ProjectData& data, const std::string& id) {
    for (LoanNode* node = data.loanHead; node != nullptr; node = node->next) {
        if (node->value.equipmentId == id && node->value.returnedOn.empty()) {
            return node;
        }
    }
    return nullptr;
}

inline const LoanNode* findActiveLoan(const ProjectData& data, const std::string& id) {
    for (const LoanNode* node = data.loanHead; node != nullptr; node = node->next) {
        if (node->value.equipmentId == id && node->value.returnedOn.empty()) {
            return node;
        }
    }
    return nullptr;
}

/* 该器材是否出现过任何借用记录（删除器材前用） */
inline bool hasAnyLoan(const ProjectData& data, const std::string& id) {
    for (const LoanNode* node = data.loanHead; node != nullptr; node = node->next) {
        if (node->value.equipmentId == id) {
            return true;
        }
    }
    return false;
}

}  // namespace detail
}  // namespace equipment

#endif /* EQUIPMENT_INTERNAL_HPP */
