cmake_minimum_required(VERSION 3.15)
project(RegexParser VERSION 1.0 LANGUAGES CXX)

option(COVERAGE "Enable code coverage" OFF)
if(COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  message(STATUS "Building with coverage flags")
  add_compile_options(-O0 -g --coverage)
  add_link_options(--coverage)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pedantic")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3")

include_directories(${CMAKE_SOURCE_DIR}/src)

include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG release-1.12.1
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

file(GLOB_RECURSE SRC_FILES 
    "${CMAKE_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/*.hpp"
    "${CMAKE_SOURCE_DIR}/src/*.h"
)

add_executable(regex-tests 
    tests/test_main.cpp
    tests/test_lexer.cpp
    tests/test_nfa.cpp
    tests/test_nfa_extra.cpp
    tests/test_converter.cpp
    tests/test_regex_parser.cpp
    src/lexer.cpp 
    src/nfa.cpp 
    src/postfix-to-suffix.cpp
)

target_link_libraries(regex-tests gtest gtest_main)

enable_testing()
add_test(NAME RegexTests COMMAND regex-tests)

if(COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    if(NOT TARGET coverage)
        find_program(GCOVR gcovr)
        if(NOT GCOVR)
            message(WARNING "gcovr not found. Install it (e.g., apt install gcovr or pip install gcovr). The 'coverage' target may fail.")
        endif()

        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fprofile-arcs -ftest-coverage")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fprofile-arcs -ftest-coverage")

        add_custom_target(coverage
            COMMAND ./regex-tests
            COMMAND ${GCOVR} 
                -r ${CMAKE_SOURCE_DIR}
                -s
                --html coverage.html 
                --html-details
                --xml coverage.xml 
                --print-summary
                --exclude=".*test.*"
                --exclude=".*googletest.*"
                --exclude=".*CMakeFiles.*"
            WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
            COMMENT "Running tests and generating coverage report"
            DEPENDS regex-tests
        )

        add_custom_target(coverage-debug
            COMMAND ${GCOVR} 
                -r ${CMAKE_SOURCE_DIR}
                -s
                --print-summary
                --verbose
            WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
            COMMENT "Debugging coverage data"
            DEPENDS regex-tests
        )
    endif()
endif()

find_program(CLANG_FORMAT "clang-format")
if(CLANG_FORMAT)
    file(GLOB_RECURSE ALL_SOURCE_FILES
        "src/*.cpp"
        "src/*.hpp"
        "src/*.h"
        "tests/*.cpp"
        "tests/*.hpp"
    )
    
    add_custom_target(
        format
        COMMAND ${CLANG_FORMAT}
        -i
        -style=file
        ${ALL_SOURCE_FILES}
        COMMENT "Running clang-format"
    )
endif()
