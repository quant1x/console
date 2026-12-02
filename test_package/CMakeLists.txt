cmake_minimum_required(VERSION 3.25)
project(console_test_package LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(quant1x-console CONFIG REQUIRED)
message(STATUS "console_test_package:"
    " quant1x-console_VERSION=${quant1x-console_VERSION}")

add_executable(console_test_package main.cpp)
target_link_libraries(console_test_package PRIVATE quant1x::console)
