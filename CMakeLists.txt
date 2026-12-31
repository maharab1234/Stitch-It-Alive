cmake_minimum_required(VERSION 3.16)
project(StitchItAlive VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

option(BUILD_TESTING "Build automated tests" OFF)
include(CTest)

# All libraries are inside external/, so no internet or Python is needed.
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(external/glfw)

add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)

add_library(glm_headers INTERFACE)
target_include_directories(glm_headers INTERFACE external/glm)
add_library(glm::glm ALIAS glm_headers)

if(MSVC)
    add_compile_options(/utf-8)
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT stitch_it_alive_single)
endif()

# Complete single-file edition. MAIN.cpp includes the camera helper and all
# application code; only the external graphics libraries are required.
add_executable(stitch_it_alive_single
    MAIN.cpp
)

# Modular edition, organized by responsibility.
set(STITCH_IT_ALIVE_MODULAR_SOURCES
    src/math_utils.cpp
    src/meshes.cpp
    src/shaders.cpp
    src/textures.cpp
    src/batch.cpp
    src/font.cpp
    src/levels.cpp
    src/state.cpp
    src/input.cpp
    src/level_flow.cpp
    src/gameplay.cpp
    src/drawing_2d.cpp
    src/hud.cpp
    src/primitives.cpp
    src/drawing_3d.cpp
    src/celebration_nature.cpp
    src/celebration_creatures.cpp
    src/kit_corner.cpp
    src/menus.cpp
    src/celebration_screen.cpp
    src/frame.cpp
    src/champion_levels.cpp
    src/championship.cpp
    src/championship_ui.cpp
    src/kantha_common.h
    src/core_types.h
    src/mesh_types.h
    src/game_types.h
    src/basic_camera.h
)

add_executable(stitch_it_alive
    src/main.cpp
    ${STITCH_IT_ALIVE_MODULAR_SOURCES}
)
target_include_directories(stitch_it_alive PRIVATE src)

foreach(target IN ITEMS stitch_it_alive_single stitch_it_alive)
    target_link_libraries(${target} PRIVATE glad)
    if(TARGET glfw)
        target_link_libraries(${target} PRIVATE glfw)
    else()
        target_link_libraries(${target} PRIVATE glfw3)
    endif()
    target_link_libraries(${target} PRIVATE glm::glm)
endforeach()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    foreach(target IN ITEMS stitch_it_alive_single stitch_it_alive)
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endforeach()
endif()

if(BUILD_TESTING)
    add_executable(undo_state_test
        tests/undo_state_test.cpp
        ${STITCH_IT_ALIVE_MODULAR_SOURCES}
    )
    target_include_directories(undo_state_test PRIVATE src)
    target_link_libraries(undo_state_test PRIVATE glad)
    if(TARGET glfw)
        target_link_libraries(undo_state_test PRIVATE glfw)
    else()
        target_link_libraries(undo_state_test PRIVATE glfw3)
    endif()
    target_link_libraries(undo_state_test PRIVATE glm::glm)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(undo_state_test PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME undo_state_test COMMAND undo_state_test)

    add_executable(championship_test
        tests/championship_test.cpp
        ${STITCH_IT_ALIVE_MODULAR_SOURCES}
    )
    target_include_directories(championship_test PRIVATE src)
    target_link_libraries(championship_test PRIVATE glad glfw glm::glm)
    add_test(NAME championship_test COMMAND championship_test)
endif()
