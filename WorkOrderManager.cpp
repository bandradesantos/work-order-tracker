#include "WorkOrderManager.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <utility>

namespace {

const char* const kHeader = "#WORKORDERS v1";

// The file format is tab-separated, one order per line:
//   id <TAB> status <TAB> dueDate <TAB> location <TAB> description
// Tabs and newlines can't appear inside a field, so they're flattened to spaces.
std::string sanitize(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    }
    return trim(out);
}

}  // namespace

int WorkOrderManager::create(const std::string& location, const std::string& description,
                             const std::string& dueDate) {
    WorkOrder wo;
    wo.id = nextId_++;
    wo.location = sanitize(location);
    wo.description = sanitize(description);
    wo.dueDate = dueDate;
    wo.status = Status::Pending;
    orders_.push_back(wo);
    return wo.id;
}

bool WorkOrderManager::updateStatus(int id, Status newStatus) {
    for (WorkOrder& wo : orders_) {
        if (wo.id == id) {
            wo.status = newStatus;
            return true;
        }
    }
    return false;
}

const WorkOrder* WorkOrderManager::find(int id) const {
    for (const WorkOrder& wo : orders_) {
        if (wo.id == id) return &wo;
    }
    return nullptr;
}

std::vector<WorkOrder> WorkOrderManager::filterByLocation(const std::string& text) const {
    const std::string needle = toLower(trim(text));
    std::vector<WorkOrder> result;
    for (const WorkOrder& wo : orders_) {
        if (toLower(wo.location).find(needle) != std::string::npos) result.push_back(wo);
    }
    return result;
}

std::vector<WorkOrder> WorkOrderManager::filterByStatus(Status status) const {
    std::vector<WorkOrder> result;
    for (const WorkOrder& wo : orders_) {
        if (wo.status == status) result.push_back(wo);
    }
    return result;
}

bool WorkOrderManager::save(const std::string& path) const {
    // Write to a temp file first so a failed save can't corrupt existing data.
    const std::string tmpPath = path + ".tmp";
    {
        std::ofstream out(tmpPath, std::ios::trunc);
        if (!out) return false;
        out << kHeader << '\n';
        for (const WorkOrder& wo : orders_) {
            out << wo.id << '\t' << statusToString(wo.status) << '\t' << wo.dueDate << '\t'
                << wo.location << '\t' << wo.description << '\n';
        }
        out.flush();
        if (!out) return false;
    }
    std::remove(path.c_str());  // rename() won't overwrite on every platform
    return std::rename(tmpPath.c_str(), path.c_str()) == 0;
}

bool WorkOrderManager::load(const std::string& path, int* skippedLines) {
    std::ifstream in(path);
    if (!in) return false;

    std::vector<WorkOrder> loaded;
    int skipped = 0;
    int maxId = 0;

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;

        std::vector<std::string> fields;
        std::stringstream ss(line);
        std::string field;
        while (std::getline(ss, field, '\t')) fields.push_back(field);
        // A trailing empty description leaves only 4 fields; treat that as invalid.
        if (fields.size() != 5) { ++skipped; continue; }

        WorkOrder wo;
        try {
            wo.id = std::stoi(fields[0]);
        } catch (...) {
            ++skipped;
            continue;
        }
        if (wo.id <= 0 || !parseStatus(fields[1], wo.status) || !isValidDate(fields[2]) ||
            std::any_of(loaded.begin(), loaded.end(),
                        [&](const WorkOrder& o) { return o.id == wo.id; })) {
            ++skipped;
            continue;
        }
        wo.dueDate = fields[2];
        wo.location = fields[3];
        wo.description = fields[4];
        maxId = std::max(maxId, wo.id);
        loaded.push_back(wo);
    }

    orders_ = std::move(loaded);
    nextId_ = maxId + 1;
    if (skippedLines) *skippedLines = skipped;
    return true;
}
