cmake_minimum_required(VERSION 3.10)
project(WorkOrderTracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(work_order_tracker
    main.cpp
    WorkOrder.cpp
    WorkOrderManager.cpp
)

if(MSVC)
    target_compile_options(work_order_tracker PRIVATE /W4)
else()
    target_compile_options(work_order_tracker PRIVATE -Wall -Wextra -pedantic)
endif()
