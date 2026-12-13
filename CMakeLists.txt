cmake_minimum_required(VERSION 3.16)
project(scout VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(scout_core STATIC
    src/search.c
    src/match.c
    src/fs_walk.c
)
target_include_directories(scout_core
    PUBLIC include
    PRIVATE src
)

add_executable(scout
    src/main.c
)
target_link_libraries(scout PRIVATE scout_core)

# Compiler warnings & MSVC CRT flag scout_core, scout, aur test_scout par lagayein
if (MSVC)
    target_compile_options(scout_core PRIVATE /W4)
    target_compile_definitions(scout_core PUBLIC _CRT_SECURE_NO_WARNINGS)
    target_compile_options(scout PRIVATE /W4)
else()
    target_compile_options(scout_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(scout PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(test_scout tests/test_scout.c)
target_link_libraries(test_scout PRIVATE scout_core)
if (MSVC)
    target_compile_options(test_scout PRIVATE /W4)
else()
    target_compile_options(test_scout PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(
    NAME scout_unit_tests
    COMMAND test_scout
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
add_test(
    NAME cli_help
    COMMAND scout -h
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
add_test(
    NAME cli_content_match
    COMMAND scout -i -e .c nested_marker tests/fixtures
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
add_test(
    NAME cli_filename_match
    COMMAND scout -f deep_note tests/fixtures
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
add_test(
    NAME cli_no_match_exits_nonzero
    COMMAND scout definitely_not_present_xyz tests/fixtures
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
set_tests_properties(cli_no_match_exits_nonzero PROPERTIES WILL_FAIL TRUE)

add_test(
    NAME cli_unknown_flag_exits_nonzero
    COMMAND scout --invalid-flag hello tests/fixtures
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
set_tests_properties(cli_unknown_flag_exits_nonzero PROPERTIES WILL_FAIL TRUE)