cmake_minimum_required(VERSION 3.21)

project(LithosDB
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LITHOS_BUILD_TESTS "Build unit tests" ON)
option(LITHOSDB_BUILD_BENCHMARKS "Build benchmarks" ON)

add_library(lithosdb STATIC
    src/status.cpp
    src/wal.cpp
    src/coding.cpp
)

target_include_directories(lithosdb
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(lithosdb
    PRIVATE
        -Wall -Wextra -Wpedantic -Werror
)

include(FetchContent)

if(LITHOS_BUILD_TESTS)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()

    add_executable(lithosdb_tests
        tests/wal_test.cpp
        tests/coding_test.cpp
    )
    target_link_libraries(lithosdb_tests
        PRIVATE
            lithosdb
            GTest::gtest_main
    )

    include(GoogleTest)
    gtest_discover_tests(lithosdb_tests)
endif()

if(LITHOSDB_BUILD_BENCHMARKS)
    FetchContent_Declare(
        googlebenchmark
        URL https://github.com/google/benchmark/archive/refs/tags/v1.9.1.zip
    )
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googlebenchmark)

    add_executable(lithosdb_bench
        benchmarks/wal_bench.cpp
    )
    target_link_libraries(lithosdb_bench
        PRIVATE
            lithosdb
            benchmark::benchmark_main
    )
endif()