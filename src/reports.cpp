#include "equipment/project_api.hpp"
#include "internal.hpp"

#include <map>
#include <string>
#include <vector>

namespace equipment {
namespace {

/* 按查询日期推导器材状态：无未归还记录→在库；应还日期早于查询日期→已逾期 */
Status statusWithDate(const ProjectData& data, const std::string& id,
                      const std::string& asOf, const LoanNode*& activeOut) {
    activeOut = detail::findActiveLoan(data, id);
    if (activeOut == nullptr) {
        return Status::Available;
    }
    if (!asOf.empty() && activeOut->value.dueOn < asOf) {
        return Status::Overdue;
    }
    return Status::Borrowed;
}

const std::string& sortKeyOf(const Equipment& item, SortKey key) {
    if (key == SortKey::Name) {
        return item.name;
    }
    if (key == SortKey::Category) {
        return item.category;
    }
    return item.id;
}

bool before(const Equipment& a, const Equipment& b, SortKey key, SortOrder order) {
    const std::string& ka = sortKeyOf(a, key);
    const std::string& kb = sortKeyOf(b, key);
    if (order == SortOrder::Descending) {
        return ka > kb;
    }
    return ka < kb;
}

/* 归并两个已排序链表：键相等时取左段，保证稳定 */
EquipmentNode* mergeNodes(EquipmentNode* left, EquipmentNode* right,
                          SortKey key, SortOrder order) {
    EquipmentNode dummy;
    EquipmentNode* tail = &dummy;
    while (left != nullptr && right != nullptr) {
        if (before(right->value, left->value, key, order)) {
            tail->next = right;
            right = right->next;
        } else {
            tail->next = left;
            left = left->next;
        }
        tail = tail->next;
    }
    tail->next = (left != nullptr) ? left : right;
    return dummy.next;
}

/* 单链表归并排序（稳定），只改指针不搬结点 */
EquipmentNode* mergeSortNodes(EquipmentNode* head, SortKey key, SortOrder order) {
    if (head == nullptr || head->next == nullptr) {
        return head;
    }
    EquipmentNode* slow = head;
    EquipmentNode* fast = head->next;
    while (fast != nullptr && fast->next != nullptr) {
        slow = slow->next;
        fast = fast->next->next;
    }
    EquipmentNode* right = slow->next;
    slow->next = nullptr;
    EquipmentNode* leftSorted = mergeSortNodes(head, key, order);
    EquipmentNode* rightSorted = mergeSortNodes(right, key, order);
    return mergeNodes(leftSorted, rightSorted, key, order);
}

}  // namespace

/* 查询：关键字为空匹配全部；否则按编号或名称的子串匹配（区分大小写）。
 * 结果按当前器材链表顺序追加；校验失败保留 rows，成功后先清空再填充 */
Result queryEquipment(const ProjectData& data, const std::string& keyword,
                      StatusFilter filter, const std::string& asOf,
                      std::vector<EquipmentRow>& rows) {
    Result result;
    const bool needsDate = (filter == StatusFilter::Borrowed || filter == StatusFilter::Overdue);
    if ((!asOf.empty() && !isValidDate(asOf)) || (needsDate && asOf.empty())) {
        result.error = Error::InvalidDate;
        return result;
    }
    rows.clear();
    for (const EquipmentNode* node = data.equipmentHead; node != nullptr; node = node->next) {
        const Equipment& item = node->value;
        if (!keyword.empty()
            && item.id.find(keyword) == std::string::npos
            && item.name.find(keyword) == std::string::npos) {
            continue;
        }
        const LoanNode* active = nullptr;
        const Status status = statusWithDate(data, item.id, asOf, active);
        const bool keep = (filter == StatusFilter::All)
                       || (filter == StatusFilter::Available && status == Status::Available)
                       || (filter == StatusFilter::Borrowed && status == Status::Borrowed)
                       || (filter == StatusFilter::Overdue && status == Status::Overdue);
        if (!keep) {
            continue;
        }
        EquipmentRow row;
        row.item = item;
        row.status = status;
        row.dueOn = (active != nullptr) ? active->value.dueOn : std::string();
        rows.push_back(row);
    }
    return result;
}

/* 排序：按编号、名称或类别字符串比较，稳定排序（相同键保持原相对顺序） */
void sortEquipment(ProjectData& data, SortKey key, SortOrder order) {
    data.equipmentHead = mergeSortNodes(data.equipmentHead, key, order);
}

/* 分类统计：在库、借出中、已逾期三列互斥，按类别字符串升序输出 */
Result countByCategory(const ProjectData& data, const std::string& asOf,
                       std::vector<CategoryCount>& counts) {
    Result result;
    if (!isValidDate(asOf)) {
        result.error = Error::InvalidDate;
        return result;
    }
    std::map<std::string, CategoryCount> table;
    for (const EquipmentNode* node = data.equipmentHead; node != nullptr; node = node->next) {
        const Equipment& item = node->value;
        CategoryCount& entry = table[item.category];
        entry.category = item.category;
        const LoanNode* active = nullptr;
        const Status status = statusWithDate(data, item.id, asOf, active);
        if (status == Status::Overdue) {
            ++entry.overdue;
        } else if (status == Status::Borrowed) {
            ++entry.borrowed;
        } else {
            ++entry.available;
        }
    }
    counts.clear();
    for (std::map<std::string, CategoryCount>::const_iterator it = table.begin();
         it != table.end(); ++it) {
        counts.push_back(it->second);
    }
    return result;
}

}  // namespace equipment
