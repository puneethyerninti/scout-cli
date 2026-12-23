cmake_minimum_required(VERSION 3.20)

project(Scout
    VERSION 1.0.0
    DESCRIPTION "Cross-platform C++20 CLI file explorer and directory analyzer"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile_commands.json for IDE tooling
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Core library (shared between the CLI executable and the test suite)
add_library(scout_core STATIC
    src/format.cpp
    src/scanner.cpp
    src/analyzer.cpp
    src/cli.cpp
)

target_include_directories(scout_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(scout_core PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(scout_core PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(scout_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

# Main CLI executable
add_executable(scout
    src/main.cpp
)

target_link_libraries(scout PRIVATE scout_core)

if(MSVC)
    target_compile_options(scout PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(scout PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

if(MINGW)
    target_link_options(scout PRIVATE -static)
endif()

# Tests
include(CTest)
if(BUILD_TESTING)
    add_executable(scout_tests
        tests/test_main.cpp
        tests/test_format.cpp
        tests/test_scanner.cpp
        tests/test_analyzer.cpp
        tests/test_cli.cpp
    )

    target_link_libraries(scout_tests PRIVATE scout_core)

    if(MSVC)
        target_compile_options(scout_tests PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(scout_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()

    if(MINGW)
        target_link_options(scout_tests PRIVATE -static)
    endif()

    add_test(NAME ScoutUnitAndIntegrationTests COMMAND scout_tests)
endif()
