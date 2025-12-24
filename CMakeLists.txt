cmake_minimum_required(VERSION 3.21)
project(compiler_project)

set(CMAKE_CXX_STANDARD 20)

# Include directories
include_directories(${PROJECT_SOURCE_DIR})

# Main executable
add_executable(compiler_project main.cpp)

# Test executables
add_executable(test_postfix test/test_postfix.cpp)
add_executable(test_fa test/test_fa.cpp)
add_executable(test_nfa_operations test/test_nfa_operations.cpp)
add_executable(test_utils test/test_utils.cpp)
add_executable(test_parser test/test_parser.cpp)
add_executable(test_integration test/test_integration.cpp)
add_executable(test_dfa_converter test/test_dfa_converter.cpp)

# New Parser Generator tests
add_executable(test_predictive_parser test/test_predictive_parser.cpp)
add_executable(test_parser_engine test/test_parser_engine.cpp)