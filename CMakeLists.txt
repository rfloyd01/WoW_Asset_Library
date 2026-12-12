cmake_minimum_required(VERSION 3.25)

project(
    WoWAssetLibrary
    VERSION 0.1.0
    LANGUAGES CXX
)

# C++ configuration
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Project options
option(WOW_BUILD_TOOLS "Build asset inspection tools" ON)
option(WOW_BUILD_TESTS "Build unit tests" ON)

option(WOW_ENABLE_WARNINGS "Enable additional warnings for project targets" OFF)
option(WOW_ENABLE_SANITIZERS "Enable address/undefined sanitizers on GNU or Clang" OFF)

function(wow_apply_quality_options target)
    if(WOW_ENABLE_WARNINGS)
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4)
        elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
    if(WOW_ENABLE_SANITIZERS)
        if(MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            message(FATAL_ERROR "WOW_ENABLE_SANITIZERS requires GNU or Clang with a non-MSVC frontend")
        endif()
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        get_target_property(target_type ${target} TYPE)
        if(NOT target_type STREQUAL "STATIC_LIBRARY")
            get_target_property(target_type ${target} TYPE)
        if(NOT target_type STREQUAL "STATIC_LIBRARY")
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endif()
        endif()
    endif()
endfunction()

include(FetchContent)

set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
set(JSON_Install OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(nlohmann_json)

# Core library
add_subdirectory(src)

# Diagnostic tools
if(WOW_BUILD_TOOLS)
    add_subdirectory(tools/asset_inspector)
endif()

# Unit tests
if(WOW_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
# Apply only to first-party targets, after optional targets have been created.
foreach(target wow_asset_library wow_asset_inspector wow_asset_tests
               wow_regression_support wow_regression_capture
               wow_regression_benchmark wow_asset_integration_tests)
    if(TARGET ${target})
        wow_apply_quality_options(${target})
    endif()
endforeach()
