cmake_minimum_required(VERSION 3.15)

project(MathLab VERSION 1.0.0 LANGUAGES C)

include(GenerateG3A)

find_package(Gint 2.1 REQUIRED)

add_executable(mathlab
    src/main.c
    src/parser.c
    src/integral.c
)

target_compile_options(mathlab PRIVATE
    -Wall
    -Wextra
    -Os
)

target_link_libraries(mathlab
    Gint::Gint
    m
)

generate_g3a(
    TARGET mathlab
    OUTPUT "MathLab.g3a"
    NAME "MathLab"
)
