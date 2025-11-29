cmake_minimum_required(VERSION 3.14)
project(cyk_parser)

set(CMAKE_CXX_STANDARD 20)

add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    -Werror
    -fsanitize=address,leak
    -O3
)

add_link_options(
    -fsanitize=address,leak
)

add_executable(CYK_PROJ
    parsers/main.cpp
    parsers/grammar.cpp
    parsers/cyk.cpp
)
