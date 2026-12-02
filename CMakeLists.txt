cmake_minimum_required(VERSION 3.20)
project(lab06 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
    AND NOT (APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "^(AppleClang|Clang)$"))
    message(FATAL_ERROR "Use GNU GCC or Clang on macOS with AddressSanitizer support")
endif()

add_compile_options(-Wall -Wextra -Wpedantic -g -fsanitize=address -fno-omit-frame-pointer)
add_link_options(-fsanitize=address)

find_package(GTest QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(googletest)
endif()

add_library(lab06_lib src/order.cpp src/shop.cpp)
target_include_directories(lab06_lib PUBLIC include)

add_executable(lab06_main src/main.cpp)
target_link_libraries(lab06_main PRIVATE lab06_lib)

add_executable(tests test/shop_test.cpp)
target_link_libraries(tests PRIVATE lab06_lib GTest::gtest_main)

enable_testing()
include(GoogleTest)

if(APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "^(AppleClang|Clang)$")
    set(detect_leaks 0)
else()
    set(detect_leaks 1)
endif()
gtest_discover_tests(
    tests
    DISCOVERY_MODE PRE_TEST
    PROPERTIES ENVIRONMENT "ASAN_OPTIONS=detect_leaks=${detect_leaks}:halt_on_error=1"
)
