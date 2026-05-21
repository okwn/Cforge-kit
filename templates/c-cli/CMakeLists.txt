cmake_minimum_required(VERSION 3.21)
project(c_cli VERSION 1.0.0 LANGUAGES C)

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
# Target: c_cli
# ============================================================================
add_executable(${PROJECT_NAME})
target_sources(${PROJECT_NAME} PRIVATE
    src/main.c
    src/cli.c
    src/version.c
)

target_include_directories(${PROJECT_NAME} PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(${PROJECT_NAME} PRIVATE c_std_17)

# ============================================================================
# Compiler Flags — after target definition
# ============================================================================
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE
        -Wall -Wextra -Wpedantic
        $<$<CONFIG:Debug>:-g -O0>
        $<$<CONFIG:Release>:-O2 -DNDEBUG>
    )
endif()

# ============================================================================
# Sanitizers (Debug builds only)
# ============================================================================
if(CMAKE_BUILD_TYPE STREQUAL "Debug" OR ENABLE_SANITIZERS)
    option(ENABLE_ASAN "Address Sanitizer" OFF)
    option(ENABLE_UBSAN "Undefined Behavior Sanitizer" OFF)
    option(ENABLE_TSAN "Thread Sanitizer" OFF)

    if(ENABLE_ASAN)
        target_compile_options(${PROJECT_NAME} PRIVATE -fsanitize=address -fno-omit-frame-pointer)
        target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=address)
    endif()

    if(ENABLE_UBSAN)
        target_compile_options(${PROJECT_NAME} PRIVATE -fsanitize=undefined -fno-omit-frame-pointer)
        target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=undefined)
    endif()

    if(ENABLE_TSAN)
        target_compile_options(${PROJECT_NAME} PRIVATE -fsanitize=thread -fno-omit-frame-pointer)
        target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=thread)
    endif()
endif()

# ============================================================================
# Testing (Catch2) — only when BUILD_TESTING is ON
# ============================================================================
if(BUILD_TESTING)
    include(FetchContent)
    FetchContent_Declare(
        catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.5.4
    )
    FetchContent_MakeAvailable(catch2)

    enable_testing()
    add_executable(${PROJECT_NAME}_tests
        tests/test_cli.c
    )
    target_link_libraries(${PROJECT_NAME}_tests PRIVATE Catch2::Catch2WithMain)
endif()

# ============================================================================
# compile_commands.json
# ============================================================================
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================================================
# Installation
# ============================================================================
install(TARGETS ${PROJECT_NAME} DESTINATION bin)