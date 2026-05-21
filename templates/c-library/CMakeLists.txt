cmake_minimum_required(VERSION 3.21)
project(mylib VERSION 1.0.0 LANGUAGES C)

# ============================================================================
# Options
# ============================================================================
option(ENABLE_C23 "Enable C23 standard (experimental)" OFF)
option(BUILD_SHARED_LIBS "Build shared library" ON)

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
# Symbol Visibility
# ============================================================================
set(DEFAULT_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

# ============================================================================
# Version Info
# ============================================================================
set(MYLIB_VERSION_MAJOR 1)
set(MYLIB_VERSION_MINOR 0)
set(MYLIB_VERSION_PATCH 0)
set(MYLIB_VERSION "${MYLIB_VERSION_MAJOR}.${MYLIB_VERSION_MINOR}.${MYLIB_VERSION_PATCH}")

# ============================================================================
# Target: mylib (static + shared)
# ============================================================================
add_library(${PROJECT_NAME})
target_sources(${PROJECT_NAME} PRIVATE
    src/mylib.c
    src/mylib_handle.c
)

target_include_directories(${PROJECT_NAME} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_include_directories(${PROJECT_NAME} PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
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
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    option(ENABLE_ASAN "Address Sanitizer" OFF)
    option(ENABLE_UBSAN "Undefined Behavior Sanitizer" OFF)

    if(ENABLE_ASAN)
        target_compile_options(${PROJECT_NAME} PRIVATE -fsanitize=address -fno-omit-frame-pointer)
        target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=address)
    endif()

    if(ENABLE_UBSAN)
        target_compile_options(${PROJECT_NAME} PRIVATE -fsanitize=undefined -fno-omit-frame-pointer)
        target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=undefined)
    endif()
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    VERSION ${MYLIB_VERSION}
    SOVERSION ${MYLIB_VERSION_MAJOR}
    PUBLIC_HEADER "include/mylib/mylib.h;include/mylib/export.h"
)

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
        tests/test_mylib.c
    )
    target_link_libraries(${PROJECT_NAME}_tests PRIVATE Catch2::Catch2WithMain ${PROJECT_NAME})
endif()

# ============================================================================
# compile_commands.json
# ============================================================================
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================================================
# Installation
# ============================================================================
install(TARGETS ${PROJECT_NAME}
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
    PUBLIC_HEADER DESTINATION include/mylib
)

install(DIRECTORY include/mylib/ DESTINATION include/mylib)