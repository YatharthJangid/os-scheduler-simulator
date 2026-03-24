cmake_minimum_required(VERSION 3.16)
project(CPUSchedulingSimulator CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------
# Core library (shared between executable and tests)
# ---------------------------------------------------------------
set(CORE_SOURCES
    src/process.cpp
    src/scheduler.cpp
    src/simulator.cpp
    src/memory_manager.cpp
)

add_library(core STATIC ${CORE_SOURCES})
target_include_directories(core PUBLIC src)

# ---------------------------------------------------------------
# Main executable
# ---------------------------------------------------------------
add_executable(scheduler src/main.cpp)
target_link_libraries(scheduler PRIVATE core)

# ---------------------------------------------------------------
# Google Test (downloaded automatically via FetchContent)
# ---------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)

# Prevent overriding the parent project's compiler/linker settings on Windows
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(run_tests tests/test_scheduling.cpp)
target_link_libraries(run_tests PRIVATE core GTest::gtest_main)
target_include_directories(run_tests PRIVATE src)

include(GoogleTest)
gtest_discover_tests(run_tests)
