# C++ Work Order Tracker

A menu-driven console program for tracking work orders. Written in standard C++17 with no external dependencies.

## Features

- **Create** a work order with a location, service description, and due date (`YYYY-MM-DD`, validated as a real calendar date). New orders start as `Pending`.
- **Update status** to `Pending`, `Scheduled`, or `Completed`.
- **Filter** by location (case-insensitive substring match) or by status.
- **Save / reload** to a plain-text file so records persist between runs. The file is loaded automatically at startup, and unsaved changes are saved automatically on exit.
- Non-completed orders whose due date has passed are flagged `[OVERDUE]` in listings.

## Build

With CMake:

```
cmake -S . -B build
cmake --build build
./build/work_order_tracker
```

Or directly with a compiler:

```
g++ -std=c++17 -Wall -Wextra -o work_order_tracker main.cpp WorkOrder.cpp WorkOrderManager.cpp
./work_order_tracker
```

## Usage

```
./work_order_tracker                # uses work_orders.txt in the current directory
./work_order_tracker myfile.txt     # use a different data file
```

## Data file format

Tab-separated, one work order per line, after a `#WORKORDERS v1` header:

```
id<TAB>status<TAB>dueDate<TAB>location<TAB>description
```

Tabs/newlines typed into fields are converted to spaces. Malformed lines are skipped on load, with a warning showing how many.

## Project layout

| File | Purpose |
| --- | --- |
| `WorkOrder.h/.cpp` | `WorkOrder` struct, `Status` enum, date and string helpers |
| `WorkOrderManager.h/.cpp` | Create/update/filter logic and file save/load |
| `main.cpp` | Menu loop and console input/output |
