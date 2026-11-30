#pragma once

#include <string>

enum class Status { Pending, Scheduled, Completed };

struct WorkOrder {
    int id = 0;
    std::string location;
    std::string description;
    std::string dueDate;  // YYYY-MM-DD (validated, so string comparison sorts correctly)
    Status status = Status::Pending;
};

// Status helpers
std::string statusToString(Status s);
// Case-insensitive; accepts full names ("pending") .
bool parseStatus(const std::string& text, Status& out);

// Date helpers
bool isValidDate(const std::string& date);  // strict YYYY-MM-DD, real calendar date
std::string todayString();                  // today's local date as YYYY-MM-DD
bool isOverdue(const WorkOrder& wo, const std::string& today);

// String helpers
std::string toLower(std::string s);
std::string trim(const std::string& s);
