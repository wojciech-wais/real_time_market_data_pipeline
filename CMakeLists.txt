cmake_minimum_required(VERSION 3.16)
project(market_data_pipeline VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Compiler warnings
add_compile_options(-Wall -Wextra -Wpedantic -O2)

# Threading
find_package(Threads REQUIRED)

# ── Library ──────────────────────────────────────────────────────────
add_library(mdp_core
    src/symbol_mapper.cpp
    src/normalizer.cpp
    src/csv_feed_source.cpp
    src/synthetic_feed_source.cpp
    src/order_book_builder.cpp
    src/rolling_window_store.cpp
    src/ohlc_builder.cpp
    src/csv_event_sink.cpp
    src/pipeline.cpp
)
target_include_directories(mdp_core PUBLIC include)
target_link_libraries(mdp_core PUBLIC Threads::Threads)

# ── Main application ────────────────────────────────────────────────
add_executable(market_data_pipeline src/main.cpp)
target_link_libraries(market_data_pipeline PRIVATE mdp_core)

# ── Benchmark ───────────────────────────────────────────────────────
add_executable(benchmark src/benchmark.cpp)
target_link_libraries(benchmark PRIVATE mdp_core)

# ── Tests ────────────────────────────────────────────────────────────
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(unit_tests
    tests/unit/test_symbol_mapper.cpp
    tests/unit/test_normalizer.cpp
    tests/unit/test_circular_buffer.cpp
    tests/unit/test_order_book_builder.cpp
    tests/unit/test_rolling_window_store.cpp
    tests/unit/test_ohlc_builder.cpp
    tests/unit/test_spsc_queue.cpp
)
target_link_libraries(unit_tests PRIVATE mdp_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(unit_tests)

add_executable(integration_tests
    tests/integration/test_pipeline.cpp
)
target_link_libraries(integration_tests PRIVATE mdp_core GTest::gtest_main)
gtest_discover_tests(integration_tests)
