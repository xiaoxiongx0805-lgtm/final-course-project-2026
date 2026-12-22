#include "equipment/project_api.hpp"

namespace equipment {
namespace {

bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

}  // namespace

/* 日期校验：严格 YYYY-MM-DD，年份 0001–9999，校验实际月天数与闰年 */
bool isValidDate(const std::string& date) {
    if (date.size() != 10) {
        return false;
    }
    for (std::size_t i = 0; i < date.size(); ++i) {
        if (i == 4 || i == 7) {
            if (date[i] != '-') {
                return false;
            }
        } else if (!isDigitChar(date[i])) {
            return false;
        }
    }
    const int year = (date[0] - '0') * 1000 + (date[1] - '0') * 100
                   + (date[2] - '0') * 10 + (date[3] - '0');
    const int month = (date[5] - '0') * 10 + (date[6] - '0');
    const int day = (date[8] - '0') * 10 + (date[9] - '0');
    if (year < 1 || month < 1 || month > 12) {
        return false;
    }
    int maxDay = 31;
    switch (month) {
        case 4: case 6: case 9: case 11:
            maxDay = 30;
            break;
        case 2:
            maxDay = isLeapYear(year) ? 29 : 28;
            break;
        default:
            break;
    }
    return day >= 1 && day <= maxDay;
}

/* 释放两条链表并把头指针置空；对空 ProjectData 调用是安全的 */
void clear(ProjectData& data) {
    EquipmentNode* equipment = data.equipmentHead;
    while (equipment != nullptr) {
        EquipmentNode* next = equipment->next;
        delete equipment;
        equipment = next;
    }
    data.equipmentHead = nullptr;

    LoanNode* loan = data.loanHead;
    while (loan != nullptr) {
        LoanNode* next = loan->next;
        delete loan;
        loan = next;
    }
    data.loanHead = nullptr;
}

}  // namespace equipment
