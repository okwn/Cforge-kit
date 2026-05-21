cmake_minimum_required(VERSION 3.21)
project(c_safe_buffer_demo VERSION 1.0.0 LANGUAGES C CXX)

# ============================================================================
# Options
# ============================================================================
option(ENABLE_C23 "Enable C23 standard (experimental)" OFF)

# ============================================================================
# C Standard
# ============================================================================
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(ENABLE_C23)
    set(CMAKE_C_STANDARD 23)
    message(STATUS "C23 experimental support enabled")
endif()

# ============================================================================
# Sanitizers - Always enabled for this demo project
# ============================================================================
if(CMAKE_BUILD_TYPE STREQUAL "Debug" OR ENABLE_SANITIZERS)
    option(ENABLE_ASAN "Address Sanitizer" ON)
    option(ENABLE_UBSAN "Undefined Behavior Sanitizer" ON)
endif()

# ============================================================================
# Target: safe_buffer_demo
# ============================================================================
add_executable(${PROJECT_NAME})
target_sources(${PROJECT_NAME} PRIVATE
    src/safe_buffer.c
    src/demo.c
)

target_include_directories(${PROJECT_NAME} PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(${PROJECT_NAME} PRIVATE c_std_17)

# Apply compiler flags after target exists
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE
        -Wall -Wextra -Wpedantic
        $<$<CONFIG:Debug>:-g -O0>
        $<$<CONFIG:Release>:-O2 -DNDEBUG>
    )
endif()

if(CMAKE_C_COMPILER_ID MATCHES "MSVC")
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W4 /WX-
    )
endif()

# Sanitizers
if(CMAKE_BUILD_TYPE STREQUAL "Debug" OR ENABLE_SANITIZERS)
    if(ENABLE_ASAN)
        target_compile_options(${PROJECT_NAME} PRIVATE -fsanitize=address -fno-omit-frame-pointer)
        target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=address)
    endif()

    if(ENABLE_UBSAN)
        target_compile_options(${PROJECT_NAME} PRIVATE -fsanitize=undefined -fno-omit-frame-pointer)
        target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=undefined)
    endif()
endif()

# ============================================================================
# Testing (Catch2)
# ============================================================================
include(FetchContent)
FetchContent_Declare(
    catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.5.4
)
FetchContent_MakeAvailable(catch2)

enable_testing()
add_executable(${PROJECT_NAME}_tests
    tests/test_safe_buffer.cpp
)
target_link_libraries(${PROJECT_NAME}_tests PRIVATE Catch2::Catch2WithMain)

target_include_directories(${PROJECT_NAME}_tests PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

# ============================================================================
# compile_commands.json
# ============================================================================
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================================================
# Installation
# ============================================================================
install(TARGETS ${PROJECT_NAME} DESTINATION bin)