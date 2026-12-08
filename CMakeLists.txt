cmake_minimum_required(VERSION 3.20)
project(ProjectBabkaros VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BABKAROS_FETCH_RAYLIB "Fetch raylib when no package is installed" ON)
option(BUILD_EXAMPLES "Build raylib examples" OFF)
option(BUILD_GAMES "Build raylib games" OFF)

find_package(raylib 5.0 QUIET)
if(NOT raylib_FOUND AND BABKAROS_FETCH_RAYLIB)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(raylib)
endif()

if(NOT TARGET raylib)
    message(FATAL_ERROR "raylib was not found. Install raylib 5.x or enable BABKAROS_FETCH_RAYLIB.")
endif()

add_executable(project_babkaros
    src/main.cpp
    src/Game.cpp
    src/Character.cpp
    src/RenderSystem.cpp
    src/AudioSystem.cpp
)

target_include_directories(project_babkaros PRIVATE include)
target_link_libraries(project_babkaros PRIVATE raylib)
target_compile_definitions(project_babkaros PRIVATE BABKAROS_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")

if(MSVC)
    target_compile_options(project_babkaros PRIVATE /W4 /permissive-)
else()
    target_compile_options(project_babkaros PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# raylib is distributed as one library; its core, shapes, textures, text, audio,
# models and shaders modules are compiled into that target. No SFML is used.

install(TARGETS project_babkaros RUNTIME DESTINATION bin)
install(DIRECTORY assets/ DESTINATION share/project_babkaros/assets)
