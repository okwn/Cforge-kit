cmake_minimum_required(VERSION 3.28)
project(myapp VERSION 1.0.0 LANGUAGES CXX)

# Require C++20 with modules support
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable C++20 modules support (EXPERIMENTAL)
# This is required for module support and is considered experimental.
# Not all compilers support this fully.
set(CMAKE_CXX_MODULES_STRICT ON)

# Export compile commands for IDEs and tooling
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Include policies
include(GNUInstallDirs)
include(CTest)

# ============================================================================
# Compiler Warnings
# ============================================================================
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # GCC support for modules is limited
    # GCC 14+ has partial support, but many features missing
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    # Clang 16+ has good module support
    add_compile_options(-Wall -Wextra -Wpedantic -fexperimental-modules)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    # MSVC 19.29+ (VS 2019 16.10+) has module support
    add_compile_options(/W4)
endif()

# ============================================================================
# Library: myapp_core (uses C++20 module interface)
# ============================================================================
# Declare the module interface unit
# The .cppm file is compiled as a module interface
add_library(mylib MODULE src/mylib.cppm src/mylib.cpp)
target_compile_features(mylib PUBLIC cxx_std_20)

# Module interface partition (if needed)
# add_library(mylib_internal_partition OBJECT src/mylib_internal.cppm)

# ============================================================================
# Executable
# ============================================================================
add_executable(myapp src/main.cpp)
target_link_libraries(myapp PRIVATE mylib)
target_compile_features(myapp PUBLIC cxx_std_20)

# ============================================================================
# Testing
# ============================================================================
enable_testing()

add_executable(test_mylib tests/test_mylib.cpp)
target_link_libraries(test_mylib PRIVATE mylib)
target_compile_features(test_mylib PUBLIC cxx_std_20)

include(CTest)
catch_discover_tests(test_mylib)

# ============================================================================
# Installation
# ============================================================================
install(TARGETS myapp mylib
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# ============================================================================
# CPack configuration
# ============================================================================
set(CPACK_PACKAGE_NAME "myapp")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "A C++20 project using experimental modules")
set(CPACK_LICENSE_FILES LICENSE)

include(CPack)

# ============================================================================
# Sanitizers: NOT SUPPORTED with modules yet
# ============================================================================
# Note: ASAN/UBSAN instrumentation with modules is not well supported.
# Module symbol information may conflict with sanitizer transformations.
# Only use sanitizers with traditional header-only code or when
# the module support is fully stable with your toolchain.