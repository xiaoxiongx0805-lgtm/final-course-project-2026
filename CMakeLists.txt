cmake_minimum_required(VERSION 3.16)
project(equipment_loan CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CORE_LIB_SOURCES
    src/common.cpp
    src/inventory.cpp
    src/storage.cpp
    src/loans.cpp
    src/reports.cpp)

set(CORE_SOURCES ${CORE_LIB_SOURCES} src/main.cpp)

add_executable(equipment_loan ${CORE_SOURCES})
target_include_directories(equipment_loan PRIVATE include)

if (MSVC)
    target_compile_options(equipment_loan PRIVATE /W4 /utf-8)
else()
    target_compile_options(equipment_loan PRIVATE -Wall -Wextra -Wpedantic)
endif()

if (WIN32)
    target_link_libraries(equipment_loan PRIVATE shell32)
    add_executable(equipment_loan_gui WIN32
        src/gui_main.cpp
        ${CORE_LIB_SOURCES}
        src/gui.rc)
    target_include_directories(equipment_loan_gui PRIVATE include src)
    target_link_libraries(equipment_loan_gui PRIVATE comctl32 comdlg32 shell32 ole32 uuid gdi32)
    if (MSVC)
        target_compile_options(equipment_loan_gui PRIVATE /W4 /utf-8)
    else()
        target_compile_options(equipment_loan_gui PRIVATE -Wall -Wextra -Wpedantic)
        target_link_options(equipment_loan_gui PRIVATE -municode)
    endif()
endif()

enable_testing()
foreach(t loans inventory storage reports flow)
    add_executable(test_${t} tests/test_${t}.cpp
        ${CORE_LIB_SOURCES})
    target_include_directories(test_${t} PRIVATE include)
    if (MSVC)
        target_compile_options(test_${t} PRIVATE /utf-8)
    endif()
    add_test(NAME ${t} COMMAND test_${t} WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endforeach()

if (WIN32)
    add_executable(test_gui_layout tests/test_gui_layout.cpp
        ${CORE_LIB_SOURCES} src/gui.rc)
    target_include_directories(test_gui_layout PRIVATE include src)
    target_link_libraries(test_gui_layout PRIVATE comctl32 comdlg32 shell32 ole32 uuid gdi32)
    if (MSVC)
        target_compile_options(test_gui_layout PRIVATE /utf-8)
    endif()
    add_test(NAME gui_layout COMMAND test_gui_layout WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endif()

find_package(Python3 COMPONENTS Interpreter QUIET)
if (Python3_Interpreter_FOUND)
    foreach(t console_menu save_path storage_load storage_save)
        add_test(NAME ${t} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/test_${t}.py" $<TARGET_FILE:equipment_loan>)
    endforeach()
endif()
