cmake_minimum_required(VERSION 3.16)
project(project_babka LANGUAGES CXX)

add_executable(project_babka
    src/main.cpp
    src/Character.cpp
    src/Game.cpp
)
target_include_directories(project_babka PRIVATE include)
target_compile_features(project_babka PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(project_babka PRIVATE /W4 /utf-8)
else()
    target_compile_options(project_babka PRIVATE -Wall -Wextra -Wpedantic)
endif()
