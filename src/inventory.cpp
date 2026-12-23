#include "equipment/project_api.hpp"
#include "internal.hpp"

namespace equipment {

/* 新增器材：校验字段 -> 编号查重 -> 追加到链表尾部 */
Result addEquipment(ProjectData& data, const Equipment& item) {
    Result result;
    if (!detail::isValidEquipmentId(item.id)
        || !detail::isValidTextField(item.name)
        || !detail::isValidTextField(item.category)) {
        result.error = Error::InvalidField;
        return result;
    }
    if (detail::findEquipment(data, item.id) != nullptr) {
        result.error = Error::DuplicateId;
        return result;
    }

    EquipmentNode* node = new EquipmentNode();
    node->value = item;
    node->next = nullptr;
    if (data.equipmentHead == nullptr) {
        data.equipmentHead = node;
    } else {
        EquipmentNode* tail = data.equipmentHead;
        while (tail->next != nullptr) {
            tail = tail->next;
        }
        tail->next = node;
    }
    return result;
}

/* 修改器材：编号建立后固定，只更新名称与类别 */
Result updateEquipment(ProjectData& data, const std::string& id,
                       const std::string& name, const std::string& category) {
    Result result;
    if (!detail::isValidEquipmentId(id)
        || !detail::isValidTextField(name)
        || !detail::isValidTextField(category)) {
        result.error = Error::InvalidField;
        return result;
    }
    EquipmentNode* node = detail::findEquipment(data, id);
    if (node == nullptr) {
        result.error = Error::EquipmentNotFound;
        return result;
    }
    node->value.name = name;
    node->value.category = category;
    return result;
}

/* 删除器材：有任何借用记录的不允许删除；摘链分删头、删中间/尾两种情况 */
Result removeEquipment(ProjectData& data, const std::string& id) {
    Result result;
    if (!detail::isValidEquipmentId(id)) {
        result.error = Error::InvalidField;
        return result;
    }
    EquipmentNode* prev = nullptr;
    EquipmentNode* cur = data.equipmentHead;
    while (cur != nullptr && cur->value.id != id) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) {
        result.error = Error::EquipmentNotFound;
        return result;
    }
    if (detail::hasAnyLoan(data, id)) {
        result.error = Error::HasLoanHistory;
        return result;
    }
    if (prev == nullptr) {
        data.equipmentHead = cur->next;
    } else {
        prev->next = cur->next;
    }
    delete cur;
    return result;
}

}  // namespace equipment
