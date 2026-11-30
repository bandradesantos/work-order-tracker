#pragma once

#include <string>
#include <vector>

#include "WorkOrder.h"

class WorkOrderManager {
public:
    // Creates a work order (status starts as Pending) and returns its new ID.
    int create(const std::string& location, const std::string& description,
               const std::string& dueDate);

    // Returns false if no work order has that ID.
    bool updateStatus(int id, Status newStatus);

    const WorkOrder* find(int id) const;

    const std::vector<WorkOrder>& all() const { return orders_; }

    // Case-insensitive substring match on location.
    std::vector<WorkOrder> filterByLocation(const std::string& text) const;
    std::vector<WorkOrder> filterByStatus(Status status) const;

    // Persistence. load() replaces the in-memory list. Lines that can't be
    // parsed are skipped and counted in skippedLines (if provided).
    bool save(const std::string& path) const;
    bool load(const std::string& path, int* skippedLines = nullptr);

private:
    std::vector<WorkOrder> orders_;
    int nextId_ = 1;
};
