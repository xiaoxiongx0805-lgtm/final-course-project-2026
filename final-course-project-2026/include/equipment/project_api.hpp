#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace equipment {

struct Equipment {
    std::string id;
    std::string name;
    std::string category;
};

struct Loan {
    std::string equipmentId;
    std::string borrowerCode;
    std::string borrowedOn;
    std::string dueOn;
    std::string returnedOn;  // Empty until the item is returned.
};

struct EquipmentNode {
    Equipment value;
    EquipmentNode* next = nullptr;
};

struct LoanNode {
    Loan value;
    LoanNode* next = nullptr;
};

// Owns both lists. Call clear before discarding the project data.
struct ProjectData {
    ProjectData() = default;
    ProjectData(const ProjectData&) = delete;
    ProjectData& operator=(const ProjectData&) = delete;

    EquipmentNode* equipmentHead = nullptr;
    LoanNode* loanHead = nullptr;
};

enum class Error {
    None,
    InvalidField,
    InvalidDate,
    DuplicateId,
    EquipmentNotFound,
    AlreadyBorrowed,
    NotBorrowed,
    HasLoanHistory,
    FileOpenFailed,
    FileReadFailed,
    InvalidFileFormat,
    FileWriteFailed
};

struct Result {
    Error error = Error::None;
    unsigned int line = 0;  // One-based input line for file errors, otherwise zero.
};

enum class Status { Available, Borrowed, Overdue };
enum class StatusFilter { All, Available, Borrowed, Overdue };
enum class SortKey { Id, Name, Category };
enum class SortOrder { Ascending, Descending };

struct EquipmentRow {
    Equipment item;
    Status status;
    std::string dueOn;  // Empty for an available item.
};

struct CategoryCount {
    std::string category;
    unsigned int available = 0;
    unsigned int borrowed = 0;
    unsigned int overdue = 0;
};

void clear(ProjectData& data);
bool isValidDate(const std::string& date);

Result addEquipment(ProjectData& data, const Equipment& item);
Result updateEquipment(ProjectData& data, const std::string& id,
                       const std::string& name, const std::string& category);
Result removeEquipment(ProjectData& data, const std::string& id);

Result borrowEquipment(ProjectData& data, const std::string& id,
                       const std::string& borrowerCode,
                       const std::string& borrowedOn, const std::string& dueOn);
Result returnEquipment(ProjectData& data, const std::string& id,
                       const std::string& returnedOn);
Result getLoanHistory(const ProjectData& data, const std::string& id,
                      std::vector<Loan>& rows);

Result queryEquipment(const ProjectData& data, const std::string& keyword,
                      StatusFilter filter, const std::string& asOf,
                      std::vector<EquipmentRow>& rows);
void sortEquipment(ProjectData& data, SortKey key, SortOrder order);
Result countByCategory(const ProjectData& data, const std::string& asOf,
                       std::vector<CategoryCount>& counts);

Result loadData(const std::filesystem::path& path, ProjectData& data);
Result saveData(const std::filesystem::path& path, const ProjectData& data);

}  // namespace equipment
