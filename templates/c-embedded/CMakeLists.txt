cmake_minimum_required(VERSION 3.21)
project(c_embedded VERSION 1.0.0 LANGUAGES C)

# ============================================================================
# Options
# ============================================================================
option(ENABLE_C23 "Enable C23 standard (experimental)" OFF)
option(CROSS_COMPILE "Enable cross-compilation mode" OFF)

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

# Default flags for bare-metal embedded
set(EMBEDDED_C_FLAGS_LIST "")
set(EMBEDDED_LD_FLAGS_LIST "")

# Cross-compilation toolchain file
if(CROSS_COMPILE)
    set(CMAKE_SYSTEM_NAME Generic)
    set(CMAKE_C_COMPILER arm-none-eabi-gcc)
    set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
    list(APPEND EMBEDDED_C_FLAGS_LIST -ffreestanding -nostdinc -fno-builtin -specs bare.specs)
    list(APPEND EMBEDDED_LD_FLAGS_LIST -nostdlib -nostartfiles -T "${LINKER_SCRIPT}")
endif()

# ============================================================================
# Target: c_embedded (no standard library) - only with CROSS_COMPILE
# ============================================================================
add_executable(${PROJECT_NAME})
target_sources(${PROJECT_NAME} PRIVATE
    src/startup.c
    src/main.c
)

target_include_directories(${PROJECT_NAME} PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Disable standard library
target_compile_definitions(${PROJECT_NAME} PRIVATE
    EMBEDDED_NO_HEAP
    $<$<CONFIG:Debug>:DEBUG=1>
)

# Apply compiler flags after target exists
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    if(CROSS_COMPILE)
        target_compile_options(${PROJECT_NAME} PRIVATE
            -Wall -Wextra -Wpedantic -Wno-unused-parameter
            ${EMBEDDED_C_FLAGS_LIST}
            $<$<CONFIG:Debug>:-g -O0>
            $<$<CONFIG:Release>:-O2 -DNDEBUG>
        )
    else()
        # Host build - normal compilation
        target_compile_options(${PROJECT_NAME} PRIVATE
            -Wall -Wextra -Wpedantic -Wno-unused-parameter
            $<$<CONFIG:Debug>:-g -O0>
            $<$<CONFIG:Release>:-O2 -DNDEBUG>
        )
    endif()
endif()

if(CMAKE_C_COMPILER_ID MATCHES "MSVC")
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W4 /WX-
    )
endif()

# Linker script for bare-metal (only when cross-compiling)
if(CROSS_COMPILE)
    target_link_options(${PROJECT_NAME} PRIVATE
        ${EMBEDDED_LD_FLAGS_LIST}
    )
endif()

# ============================================================================
# Host-Based Tests (run on development machine)
# These are only built when NOT cross-compiling
# ============================================================================
if(NOT CROSS_COMPILE)
    enable_testing()
    add_executable(${PROJECT_NAME}_host_tests
        tests/test_hardware.c
    )
    target_compile_definitions(${PROJECT_NAME}_host_tests PRIVATE HOST_TEST=1)

    target_include_directories(${PROJECT_NAME}_host_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    # For host testing, we need standard library - use regular flags
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${PROJECT_NAME}_host_tests PRIVATE
            -Wall -Wextra -Wpedantic
            $<$<CONFIG:Debug>:-g -O0>
            $<$<CONFIG:Release>:-O2 -DNDEBUG>
        )
    endif()
endif()

# ============================================================================
# compile_commands.json
# ============================================================================
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================================================
# Installation
# ============================================================================
install(TARGETS ${PROJECT_NAME} DESTINATION bin)