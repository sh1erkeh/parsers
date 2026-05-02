cmake_minimum_required(VERSION 3.14)
project(earley_parser)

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

add_executable(EARLEY_PROJ
    parsers/main.cpp
    parsers/grammar.cpp
    parsers/earley.cpp
)
