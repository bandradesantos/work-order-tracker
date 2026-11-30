#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "WorkOrder.h"
#include "WorkOrderManager.h"

namespace {

const char* const kDefaultDataFile = "work_orders.txt";

// ---------- Input helpers ----------

// Reads one line. Returns false on end-of-input (Ctrl+D / Ctrl+Z / closed pipe).
bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    if (!std::getline(std::cin, out)) return false;
    out = trim(out);
    return true;
}

// Keeps asking until the person enters a non-empty value. Returns false on EOF.
bool readRequired(const std::string& prompt, std::string& out) {
    while (true) {
        if (!readLine(prompt, out)) return false;
        if (!out.empty()) return true;
        std::cout << "  This field can't be empty.\n";
    }
}

bool readDate(const std::string& prompt, std::string& out) {
    while (true) {
        if (!readLine(prompt, out)) return false;
        if (isValidDate(out)) return true;
        std::cout << "  Please enter a real date as YYYY-MM-DD (e.g. 2026-12-15).\n";
    }
}

// Returns false on EOF; sets ok=false if the input wasn't a valid positive integer.
bool readInt(const std::string& prompt, int& value, bool& ok) {
    std::string line;
    if (!readLine(prompt, line)) return false;
    ok = false;
    if (line.empty() || line.size() > 9) return true;
    for (char c : line) {
        if (c < '0' || c > '9') return true;
    }
    value = std::stoi(line);
    ok = true;
    return true;
}

bool readStatus(Status& status) {
    std::cout << "  1) Pending\n  2) Scheduled\n  3) Completed\n";
    while (true) {
        std::string line;
        if (!readLine("  Choose a status (1-3, or name): ", line)) return false;
        if (line == "1") { status = Status::Pending;   return true; }
        if (line == "2") { status = Status::Scheduled; return true; }
        if (line == "3") { status = Status::Completed; return true; }
        if (parseStatus(line, status)) return true;
        std::cout << "  Not a valid status.\n";
    }
}

bool confirm(const std::string& prompt) {
    std::string line;
    if (!readLine(prompt + " (y/n): ", line)) return false;
    return !line.empty() && (line[0] == 'y' || line[0] == 'Y');
}

// ---------- Output helpers ----------

std::string clip(const std::string& s, size_t width) {
    if (s.size() <= width) return s;
    return s.substr(0, width - 3) + "...";
}

void printOrders(const std::vector<WorkOrder>& orders) {
    if (orders.empty()) {
        std::cout << "\n  No matching work orders.\n";
        return;
    }
    const std::string today = todayString();
    std::cout << "\n"
              << std::left << std::setw(5) << "ID" << std::setw(11) << "Status" << std::setw(12)
              << "Due" << std::setw(22) << "Location" << "Service\n"
              << std::string(78, '-') << "\n";
    for (const WorkOrder& wo : orders) {
        std::cout << std::left << std::setw(5) << wo.id << std::setw(11)
                  << statusToString(wo.status) << std::setw(12) << wo.dueDate << std::setw(22)
                  << clip(wo.location, 20) << clip(wo.description, 27);
        if (isOverdue(wo, today)) std::cout << "  [OVERDUE]";
        std::cout << "\n";
    }
    std::cout << "\n  " << orders.size() << " work order(s).\n";
}

void printMenu(bool unsaved) {
    std::cout << "\n===== Work Order Tracker =====" << (unsaved ? "  (unsaved changes)" : "")
              << "\n"
              << " 1. Create work order\n"
              << " 2. Update work order status\n"
              << " 3. List all work orders\n"
              << " 4. Filter by location\n"
              << " 5. Filter by status\n"
              << " 6. Save to file\n"
              << " 7. Reload from file (discards unsaved changes)\n"
              << " 8. Exit\n";
}

// ---------- Menu actions (each returns false if input ended) ----------

bool createOrder(WorkOrderManager& mgr, bool& unsaved) {
    std::string location, description, due;
    std::cout << "\n-- New work order --\n";
    if (!readRequired("Location: ", location)) return false;
    if (!readRequired("Service description: ", description)) return false;
    if (!readDate("Due date (YYYY-MM-DD): ", due)) return false;

    const int id = mgr.create(location, description, due);
    unsaved = true;
    std::cout << "  Created work order #" << id << " (Pending).\n";
    if (due < todayString()) {
        std::cout << "  Note: that due date is already in the past.\n";
    }
    return true;
}

bool updateOrder(WorkOrderManager& mgr, bool& unsaved) {
    if (mgr.all().empty()) {
        std::cout << "\n  There are no work orders yet.\n";
        return true;
    }
    int id = 0;
    bool ok = false;
    std::cout << "\n-- Update status --\n";
    if (!readInt("Work order ID: ", id, ok)) return false;
    if (!ok) {
        std::cout << "  Please enter a valid ID number.\n";
        return true;
    }
    const WorkOrder* wo = mgr.find(id);
    if (!wo) {
        std::cout << "  No work order with ID " << id << ".\n";
        return true;
    }
    std::cout << "  #" << wo->id << " at " << wo->location << " is currently "
              << statusToString(wo->status) << ".\n";
    Status newStatus;
    if (!readStatus(newStatus)) return false;
    mgr.updateStatus(id, newStatus);
    unsaved = true;
    std::cout << "  Work order #" << id << " is now " << statusToString(newStatus) << ".\n";
    return true;
}

bool filterByLocation(const WorkOrderManager& mgr) {
    std::string text;
    std::cout << "\n-- Filter by location --\n";
    if (!readRequired("Location contains: ", text)) return false;
    printOrders(mgr.filterByLocation(text));
    return true;
}

bool filterByStatus(const WorkOrderManager& mgr) {
    std::cout << "\n-- Filter by status --\n";
    Status status;
    if (!readStatus(status)) return false;
    printOrders(mgr.filterByStatus(status));
    return true;
}

void saveOrders(const WorkOrderManager& mgr, const std::string& path, bool& unsaved) {
    if (mgr.save(path)) {
        unsaved = false;
        std::cout << "\n  Saved " << mgr.all().size() << " work order(s) to " << path << ".\n";
    } else {
        std::cout << "\n  ERROR: could not write to " << path << ".\n";
    }
}

void loadOrders(WorkOrderManager& mgr, const std::string& path, bool& unsaved, bool startup) {
    int skipped = 0;
    if (mgr.load(path, &skipped)) {
        unsaved = false;
        std::cout << (startup ? "Loaded " : "\n  Loaded ") << mgr.all().size()
                  << " work order(s) from " << path << ".\n";
        if (skipped > 0) {
            std::cout << "  Warning: skipped " << skipped << " unreadable line(s).\n";
        }
    } else if (startup) {
        std::cout << "No saved data found at " << path << " - starting with an empty list.\n";
    } else {
        std::cout << "\n  Could not open " << path << " (nothing to reload yet).\n";
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    const std::string dataFile = (argc > 1) ? argv[1] : kDefaultDataFile;

    WorkOrderManager mgr;
    bool unsaved = false;

    loadOrders(mgr, dataFile, unsaved, true);

    bool running = true;
    while (running) {
        printMenu(unsaved);
        int choice = 0;
        bool ok = false;
        if (!readInt("Choose an option (1-8): ", choice, ok)) break;  // end of input
        if (!ok) {
            std::cout << "\n  Please enter a number from 1 to 8.\n";
            continue;
        }

        bool inputOpen = true;
        switch (choice) {
            case 1: inputOpen = createOrder(mgr, unsaved); break;
            case 2: inputOpen = updateOrder(mgr, unsaved); break;
            case 3: printOrders(mgr.all()); break;
            case 4: inputOpen = filterByLocation(mgr); break;
            case 5: inputOpen = filterByStatus(mgr); break;
            case 6: saveOrders(mgr, dataFile, unsaved); break;
            case 7:
                if (!unsaved || confirm("\n  Discard unsaved changes and reload?")) {
                    loadOrders(mgr, dataFile, unsaved, false);
                }
                break;
            case 8: running = false; break;
            default: std::cout << "\n  Please enter a number from 1 to 8.\n";
        }
        if (!inputOpen) break;
    }

    // Records should still be there next run, so save on the way out if needed.
    if (unsaved) {
        std::cout << "\nSaving changes...\n";
        saveOrders(mgr, dataFile, unsaved);
    }
    std::cout << "Goodbye!\n";
    return 0;
}
