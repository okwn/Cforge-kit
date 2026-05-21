cmake_minimum_required(VERSION 3.16)
project(mylib VERSION 1.0.0 LANGUAGES CXX)

# =============================================================================
# Options
# =============================================================================
option(MYLIB_BUILD_TESTS "Build tests" ON)
option(MYLIB_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)

# =============================================================================
# Compiler Setup
# =============================================================================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for tooling
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Detect compiler
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  set(MY_COMPILER_GCC_OR_CLANG 1)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  set(MY_COMPILER_GCC_OR_CLANG 1)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
  set(MY_COMPILER_GCC_OR_CLANG 1)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  set(MY_COMPILER_GCC_OR_CLANG 0)
endif()

# =============================================================================
# Warnings - GCC/Clang
# =============================================================================
if(MY_COMPILER_GCC_OR_CLANG)
  add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    $<$<BOOL:${MYLIB_WARNINGS_AS_ERRORS}>:-Werror>
    -fdiagnostics-color=always
  )

  # Additional warnings
  add_compile_options(
    -Wconversion
    -Wshadow
    -Wnull-dereference
    -Wdouble-promotion
    -Wformat=2
  )
endif()

# =============================================================================
# Warnings - MSVC
# =============================================================================
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  add_compile_options(
    /W4
    $<$<BOOL:${MYLIB_WARNINGS_AS_ERRORS}>:/WX>
    /utf-8
    /permissive-
  )
endif()

# =============================================================================
# Header-Only Library Target
# =============================================================================
add_library(mylib INTERFACE)
add_library(mylib::mylib ALIAS mylib)

target_include_directories(mylib INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

# C++20 requirement
target_compile_features(mylib INTERFACE cxx_std_20)

# =============================================================================
# Installation
# =============================================================================
include(GNUInstallDirs)

install(
  DIRECTORY include/
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(
  TARGETS mylib
  EXPORT mylibTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(
  EXPORT mylibTargets
  FILE mylibTargets.cmake
  NAMESPACE mylib::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mylib
)

include(CMakePackageConfigHelpers)
configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/mylibConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/mylibConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mylib
)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/mylibConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)
install(
  FILES
    ${CMAKE_CURRENT_BINARY_DIR}/mylibConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/mylibConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mylib
)

# =============================================================================
# Testing
# =============================================================================
# Only build tests when this is the top-level project (not included via add_subdirectory)
if(MYLIB_BUILD_TESTS AND PROJECT_IS_TOP_LEVEL)
  enable_testing()
  add_subdirectory(tests)
endif()