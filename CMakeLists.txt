cmake_minimum_required(VERSION 3.16)
project(equipment_loan CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CORE_SOURCES
    src/common.cpp
    src/inventory.cpp
    src/storage.cpp
    src/loans.cpp
    src/reports.cpp
    src/main.cpp)

add_executable(equipment_loan ${CORE_SOURCES})
target_include_directories(equipment_loan PRIVATE include)

if (MSVC)
    target_compile_options(equipment_loan PRIVATE /W4 /utf-8)
else()
    target_compile_options(equipment_loan PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
foreach(t loans inventory storage reports flow)
    add_executable(test_${t} tests/test_${t}.cpp
        src/common.cpp src/inventory.cpp src/storage.cpp src/loans.cpp src/reports.cpp)
    target_include_directories(test_${t} PRIVATE include)
    if (MSVC)
        target_compile_options(test_${t} PRIVATE /utf-8)
    endif()
    add_test(NAME ${t} COMMAND test_${t} WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endforeach()
