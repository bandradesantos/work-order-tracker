#include "WorkOrder.h"

#include <algorithm>
#include <cctype>
#include <ctime>

std::string statusToString(Status s) {
    switch (s) {
        case Status::Pending:   return "Pending";
        case Status::Scheduled: return "Scheduled";
        case Status::Completed: return "Completed";
    }
    return "Unknown";
}

bool parseStatus(const std::string& text, Status& out) {
    const std::string t = toLower(trim(text));
    if (t == "pending")   { out = Status::Pending;   return true; }
    if (t == "scheduled") { out = Status::Scheduled; return true; }
    if (t == "completed") { out = Status::Completed; return true; }
    return false;
}

bool isValidDate(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (size_t i = 0; i < date.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(date[i]))) return false;
    }
    const int year = std::stoi(date.substr(0, 4));
    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));
    if (year < 1900 || month < 1 || month > 12 || day < 1) return false;

    static const int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[month - 1];
    const bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (month == 2 && leap) maxDay = 29;
    return day <= maxDay;
}

std::string todayString() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buf[16];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", &local);
    return buf;
}

bool isOverdue(const WorkOrder& wo, const std::string& today) {
    return wo.status != Status::Completed && wo.dueDate < today;
}

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}
