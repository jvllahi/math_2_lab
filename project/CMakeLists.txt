cmake_minimum_required(VERSION 3.24)
project(OrbitingCube LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build configuration" FORCE)
endif()

set(USE "assignment" CACHE STRING "Project implementation: assignment or solution")
set_property(CACHE USE PROPERTY STRINGS assignment solution)
option(PROJECT_BUILD_UI "Build the SDL3/OpenGL viewer" ON)
option(PROJECT_BUILD_TESTS "Build the headless tests" OFF)

set(labs "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(PROJECT_LAB1_DIR "${labs}/lab1/assignment" CACHE PATH "Completed Lab 1 sources")
set(PROJECT_LAB2_DIR "${labs}/lab2/assignment" CACHE PATH "Completed Lab 2 sources")
set(PROJECT_LAB3_DIR "${labs}/lab3/assignment" CACHE PATH "Completed Lab 3 sources")

if(USE STREQUAL "assignment")
    set(lab1_include "${PROJECT_LAB1_DIR}")
    set(lab2_include "${PROJECT_LAB2_DIR}")
    set(lab3_include "${PROJECT_LAB3_DIR}")
    set(lab1_src "${lab1_include}")
    set(lab2_src "${lab2_include}")
    set(lab3_src "${lab3_include}")
elseif(USE STREQUAL "solution")
    set(lab1_include "${labs}/lab1/assignment")
    set(lab2_include "${labs}/lab2/assignment")
    set(lab3_include "${labs}/lab3/assignment")
    set(lab1_src "${CMAKE_CURRENT_SOURCE_DIR}/solution/labs")
    set(lab2_src "${lab1_src}")
    set(lab3_src "${lab1_src}")
else()
    message(FATAL_ERROR "USE must be either assignment or solution.")
endif()

# Lab 3 supplies the compatible geometry, storage, and homogeneous products for all three labs.
set(lab_helpers "${labs}/lab3/helpers")
set(lab_sources
    "${lab1_src}/LinAlgebra.cpp"
    "${lab2_src}/Matrix3x3.cpp"
    "${lab2_src}/Quat.cpp"
    "${lab3_src}/Matrix4x4.cpp"
    "${lab_helpers}/Geometry.cpp"
    "${lab_helpers}/Numerics.cpp"
    "${lab_helpers}/Homogeneous.cpp"
)
set(lab_headers
    "${lab1_include}/LinAlgebra.hpp"
    "${lab2_include}/Matrix3x3.hpp"
    "${lab2_include}/Quat.hpp"
    "${lab3_include}/Matrix4x4.hpp"
    "${lab_helpers}/Geometry.hpp"
    "${lab_helpers}/Numerics.hpp"
)
set(implementation
    "${CMAKE_CURRENT_SOURCE_DIR}/${USE}/Motion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/${USE}/Pipeline.cpp")
foreach(required IN LISTS lab_sources lab_headers implementation)
    if(NOT EXISTS "${required}" OR IS_DIRECTORY "${required}")
        message(FATAL_ERROR "Missing required file: ${required}. See project/README.md.")
    endif()
endforeach()

add_library(project_labs STATIC ${lab_sources} ${lab_headers})
target_include_directories(project_labs PUBLIC "${lab1_include}" "${lab2_include}"
    "${lab3_include}" "${lab_helpers}")

# Both implementations share the public contracts next to the student sources.
add_library(cube_core STATIC ${implementation}
    assignment/Motion.hpp assignment/Pipeline.hpp core/Scene.cpp core/Scene.hpp)
target_include_directories(cube_core PUBLIC assignment core)
target_link_libraries(cube_core PUBLIC project_labs)

function(cube_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()
cube_warnings(cube_core)

if(PROJECT_BUILD_TESTS)
    enable_testing()
    find_package(GTest CONFIG QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()
    add_executable(cube_tests tests/TestPipeline.cpp)
    target_link_libraries(cube_tests PRIVATE cube_core GTest::gtest_main)
    cube_warnings(cube_tests)
    include(GoogleTest)
    gtest_discover_tests(cube_tests)
endif()

if(PROJECT_BUILD_UI)
    include(FetchContent)
    find_package(OpenGL REQUIRED)

    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL3
        URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.2.30.tar.gz
        URL_HASH SHA256=8bfb8f70a72f216dff66cde64b9d7b863d5e8aa46be7f2fd400d7f1f9baafe76
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_Declare(imgui
        URL https://github.com/ocornut/imgui/archive/refs/tags/v1.92.6.tar.gz
        URL_HASH SHA256=5b17c01f69545bde732b14936d89ce0f508adb83e8b56fa82448371845172bc3
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(SDL3 imgui)

    add_library(project_imgui STATIC
        "${imgui_SOURCE_DIR}/imgui.cpp"
        "${imgui_SOURCE_DIR}/imgui_draw.cpp"
        "${imgui_SOURCE_DIR}/imgui_tables.cpp"
        "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
        "${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp"
        "${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp")
    target_include_directories(project_imgui SYSTEM PUBLIC "${imgui_SOURCE_DIR}" "${imgui_SOURCE_DIR}/backends")
    target_link_libraries(project_imgui PUBLIC SDL3::SDL3 OpenGL::GL)

    add_executable(orbiting_cube app/main.cpp app/WireRenderer.cpp app/WireRenderer.hpp)
    target_link_libraries(orbiting_cube PRIVATE cube_core project_imgui)
    target_compile_definitions(orbiting_cube PRIVATE NOMINMAX)
    cube_warnings(orbiting_cube)
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT orbiting_cube)
    # A generator expression keeps Visual Studio from appending a configuration directory.
    set_target_properties(orbiting_cube PROPERTIES RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/bin>")
endif()
