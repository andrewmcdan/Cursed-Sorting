cmake_minimum_required(VERSION 3.20)

project(CursedSorting LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(cursed_sorting
    src/main.cpp
    src/app.cpp
    src/algorithms.cpp
    src/renderer.cpp
    src/self_test.cpp
    src/terminal.cpp
)

target_include_directories(cursed_sorting PRIVATE src)

if (MSVC)
    target_compile_options(cursed_sorting PRIVATE /W4 /permissive-)
else()
    target_compile_options(cursed_sorting PRIVATE -Wall -Wextra -pedantic)
endif()
