cmake_minimum_required(VERSION 3.16)
project(hft_simulation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Compiler warnings
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Shared source files (everything except main)
set(LIB_SOURCES
    src/order_book.cpp
    src/matching_engine.cpp
    src/market_maker.cpp
    src/simulator.cpp
)

# Main simulation executable
add_executable(hft_sim ${LIB_SOURCES} src/main.cpp)
target_include_directories(hft_sim PRIVATE include)

# Test executable
enable_testing()
add_executable(hft_tests ${LIB_SOURCES} tests/test_order_book.cpp)
target_include_directories(hft_tests PRIVATE include)
add_test(NAME hft_tests COMMAND hft_tests)
