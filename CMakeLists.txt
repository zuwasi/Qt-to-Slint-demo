# Copyright (C) 2026 Engineering Software Lab (ESL)
# SPDX-License-Identifier: GPL-3.0-only

cmake_minimum_required(VERSION 3.21)
project(qt_to_slint_coffee VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(COFFEE_BUILD_GUI "Build the Slint Coffee Machine GUI executable" ON)
option(COFFEE_BUILD_TESTS "Build the C++20 coffee_core functional test suite" ON)
option(COFFEE_BUILD_GUI_TESTS "Build the live Slint event-loop timer integration test" ON)

# Portable C++20 business logic and state machine (zero GUI toolkit dependency)
add_library(coffee_core STATIC
    slint-coffee/src/coffee_machine.cpp
    slint-coffee/src/coffee_machine.hpp
)
target_include_directories(coffee_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/slint-coffee/src"
)

if(MSVC)
    target_compile_options(coffee_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(coffee_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

if(COFFEE_BUILD_TESTS)
    enable_testing()
    add_executable(test_coffee_machine tests/test_coffee_machine.cpp)
    target_link_libraries(test_coffee_machine PRIVATE coffee_core)
    if(MSVC)
        target_compile_options(test_coffee_machine PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_coffee_machine PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME coffee_core_functional_tests COMMAND test_coffee_machine)
endif()

if(COFFEE_BUILD_GUI)
    include(FetchContent)
    # Pinned immutable Slint v1.19.1 commit (released 2026-11-24, GPLv3)
    set(SLINT_PINNED_COMMIT "5d235f5fbf237c74d18c1c6af4dd1821fe46acd0" CACHE STRING "Immutable Slint Git commit SHA")

    # Prefer lightweight, deterministic renderers (femtovg + software fallback); avoid heavy Skia download by default
    set(SLINT_FEATURE_RENDERER_SKIA OFF CACHE BOOL "Disable Skia renderer by default")
    set(SLINT_FEATURE_RENDERER_FEMTOVG ON CACHE BOOL "Enable FemtoVG OpenGL renderer")
    set(SLINT_FEATURE_RENDERER_SOFTWARE ON CACHE BOOL "Enable software renderer fallback")

    FetchContent_Declare(
        Slint
        GIT_REPOSITORY https://github.com/slint-ui/slint.git
        GIT_TAG ${SLINT_PINNED_COMMIT}
        SOURCE_SUBDIR api/cpp
    )
    FetchContent_MakeAvailable(Slint)

    add_library(coffee_ui STATIC
        slint-coffee/src/app_controller.cpp
        slint-coffee/src/app_controller.hpp
    )
    target_link_libraries(coffee_ui PUBLIC coffee_core Slint::Slint)
    set_target_properties(coffee_ui PROPERTIES SLINT_EMBED_RESOURCES embed-files)
    slint_target_sources(coffee_ui slint-coffee/ui/app_window.slint)
    target_include_directories(coffee_ui PUBLIC "${CMAKE_CURRENT_BINARY_DIR}")

    add_executable(slint-coffee
        slint-coffee/src/main.cpp
    )
    target_link_libraries(slint-coffee PRIVATE coffee_ui)

    if(WIN32)
        # Copy Slint runtime DLL beside executable for self-contained execution
        add_custom_command(TARGET slint-coffee POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:slint-coffee>
                $<TARGET_FILE_DIR:slint-coffee>
            COMMAND_EXPAND_LISTS
        )
    endif()

    if(COFFEE_BUILD_TESTS AND COFFEE_BUILD_GUI_TESTS)
        add_executable(test_slint_gui_timer
            tests/test_slint_gui_timer.cpp
        )
        target_link_libraries(test_slint_gui_timer PRIVATE coffee_ui)
        if(WIN32)
            add_custom_command(TARGET test_slint_gui_timer POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_RUNTIME_DLLS:test_slint_gui_timer>
                    $<TARGET_FILE_DIR:test_slint_gui_timer>
                COMMAND_EXPAND_LISTS
            )
        endif()
        add_test(NAME slint_gui_timer_integration_tests COMMAND test_slint_gui_timer)
    endif()
endif()
