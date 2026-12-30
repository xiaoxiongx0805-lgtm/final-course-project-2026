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

/* 按 UTF-8 解码。拒绝截断、过长编码、代理项和超出 Unicode 范围的值。 */
inline bool hasForbiddenChar(const std::string& value) {
    std::size_t i = 0;
    while (i < value.size()) {
        const unsigned char first = value[i++];
        if (first < 0x80) {
            if (first == '|' || first < 0x20 || first == 0x7f) {
                return true;
            }
            continue;
        }
        if (first < 0xc2 || first > 0xf4) {
            return true;
        }
        const int count = first < 0xe0 ? 1 : (first < 0xf0 ? 2 : 3);
        unsigned int code = first & (0x3f >> count);
        for (int k = 0; k < count; ++k) {
            if (i == value.size()) {
                return true;
            }
            const unsigned char next = value[i++];
            if ((next & 0xc0) != 0x80) {
                return true;
            }
            code = (code << 6) | (next & 0x3f);
        }
        if (code <= 0x9f || (count == 2 && code < 0x800)
            || (count == 3 && code < 0x10000)
            || (code >= 0xd800 && code <= 0xdfff) || code > 0x10ffff) {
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
