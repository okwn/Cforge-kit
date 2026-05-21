cmake_minimum_required(VERSION 3.16)
project(mylib_tests CXX)

# =============================================================================
# Test Configuration
# =============================================================================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Export compile commands for tooling
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Detect compiler
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    -fdiagnostics-color=always
  )
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  add_compile_options(/W4 /utf-8)
endif()

# =============================================================================
# doctest FetchContent
# =============================================================================
include(FetchContent)
FetchContent_Declare(
  doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG v2.4.17
  GIT_SHALLOW FALSE
)
FetchContent_MakeAvailable(doctest)

# =============================================================================
# Test Executable
# =============================================================================
add_executable(test_mylib_exe
  ${CMAKE_CURRENT_SOURCE_DIR}/test_mylib.cpp
)

target_link_libraries(test_mylib_exe PRIVATE
  mylib
  doctest::doctest
)

target_include_directories(test_mylib_exe PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

# Enable testing
enable_testing()

# Register test
add_test(NAME mylib_tests COMMAND test_mylib_exe)