cmake_minimum_required(VERSION 3.25)

project(quant1x_console
    VERSION 0.1.0
    DESCRIPTION "Quant1X 终端基础能力：终端颜色与字符宽度"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(console STATIC
    console/ansi.cpp
    console/color.cpp
    console/emoji.cpp
    console/key.cpp
    console/stream.cpp
    console/term.cpp
    console/width.cpp
)
add_library(quant1x::console ALIAS console)

target_include_directories(console PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(console PUBLIC cxx_std_20)
target_compile_definitions(console PUBLIC CONSOLE_VERSION="${PROJECT_VERSION}")

if (MSVC)
    target_compile_options(console PRIVATE /utf-8 /W3)
else ()
    target_compile_options(console PRIVATE -Wall -Wextra)
endif ()
if (WIN32)
    target_compile_definitions(console PRIVATE _CRT_SECURE_NO_WARNINGS)
endif ()

option(CONSOLE_COVERAGE "Enable clang coverage instrumentation" OFF)
if (CONSOLE_COVERAGE)
    if (NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "CONSOLE_COVERAGE 需要 clang++")
    endif ()
    target_compile_options(console PUBLIC
        -fprofile-instr-generate
        -fcoverage-mapping)
    target_link_options(console PUBLIC -fprofile-instr-generate)
    target_compile_definitions(console PUBLIC CONSOLE_COVERAGE_BUILD)
endif ()

option(CONSOLE_BUILD_TESTS "Build console C++ tests" ON)
if (CONSOLE_BUILD_TESTS)
    enable_testing()
    add_executable(console_tests tests/console_test.cpp)
    target_link_libraries(console_tests PRIVATE console)
    if (MSVC)
        target_compile_options(console_tests PRIVATE /utf-8)
        target_compile_definitions(console_tests PRIVATE
            _CRT_SECURE_NO_WARNINGS)
    endif ()
    add_test(NAME console_tests
        COMMAND console_tests
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/parity_cases_console_rs.tsv)
endif ()
