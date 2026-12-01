cmake_minimum_required(VERSION 3.16)
project(TaskScheduler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(${CMAKE_SOURCE_DIR}/src)

# Core library (all logic lives here, so tests and the CLI share it)
add_library(scheduler_lib STATIC
    src/version.cpp
    src/task_graph.cpp
    src/critical_path.cpp
    src/priority_policy.cpp
    src/list_scheduler.cpp
    src/parser.cpp
    src/report.cpp
)

# Command-line executable
add_executable(scheduler src/main.cpp)
target_link_libraries(scheduler PRIVATE scheduler_lib)

# Google Test
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(scheduler_tests
    tests/test_smoke.cpp
    tests/test_graph.cpp
    tests/test_critical_path.cpp
    tests/test_scheduler.cpp
    tests/test_parser.cpp
    tests/test_integration.cpp
    tests/test_random.cpp
)
target_link_libraries(scheduler_tests PRIVATE scheduler_lib GTest::gtest_main)
add_test(NAME all_tests COMMAND scheduler_tests)