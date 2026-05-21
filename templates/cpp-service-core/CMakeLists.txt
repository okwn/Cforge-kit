cmake_minimum_required(VERSION 3.21)
project(myService VERSION 1.0.0 LANGUAGES CXX)

# =============================================================================
# Options
# =============================================================================
option(MYSERVICE_BUILD_TESTS "Build tests" ON)
option(MYSERVICE_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)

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
    $<$<BOOL:${MYSERVICE_WARNINGS_AS_ERRORS}>:-Werror>
    -fdiagnostics-color=always
  )

  # Additional warnings
  add_compile_options(
    -Wconversion
    -Wshadow
    -Wnull-dereference
    -Wdouble-promotion
    -Wformat=2
    -Wold-style-cast
    -Woverloaded-virtual
    -Wnon-virtual-dtor
  )
endif()

# =============================================================================
# Warnings - MSVC
# =============================================================================
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  add_compile_options(
    /W4
    $<$<BOOL:${MYSERVICE_WARNINGS_AS_ERRORS}>:/WX>
    /utf-8
    /permissive-
    /wd4127   # conditional expression is constant
    /wd4718   # function call has a constant result
  )
endif()

# =============================================================================
# Service Executable Target
# =============================================================================
add_executable(myService
  src/main.cpp
  src/server.cpp
  src/handlers.cpp
  src/config.cpp
  src/logger.cpp
)

target_include_directories(myService PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(myService PRIVATE cxx_std_20)

# Platform-specific libraries
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  target_link_libraries(myService PRIVATE pthread)
endif()

# =============================================================================
# Installation
# =============================================================================
include(GNUInstallDirs)

install(
  TARGETS myService
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(
  DIRECTORY include/
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# =============================================================================
# Testing
# =============================================================================
if(MYSERVICE_BUILD_TESTS AND PROJECT_IS_TOP_LEVEL)
  enable_testing()
  add_subdirectory(tests)
endif()