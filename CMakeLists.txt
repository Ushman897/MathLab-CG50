
cmake_minimum_required(VERSION 3.15)

project(MathLab VERSION 1.0.0 LANGUAGES C)

find_package(Gint 2.1 REQUIRED)

add_executable(mathlab
    src/main.c
)

target_link_libraries(mathlab Gint::Gint)

generate_g3a(
    TARGET mathlab
    OUTPUT "MathLab.g3a"
    NAME "MathLab"
)
