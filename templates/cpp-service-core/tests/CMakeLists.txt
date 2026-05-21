cmake_minimum_required(VERSION 3.20)
project(myService_tests CXX)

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
# Test Executables
# =============================================================================
add_executable(test_handlers_exe
  ${CMAKE_CURRENT_SOURCE_DIR}/test_handlers.cpp
)

target_link_libraries(test_handlers_exe PRIVATE
  doctest::doctest
)

target_include_directories(test_handlers_exe PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

add_executable(test_config_exe
  ${CMAKE_CURRENT_SOURCE_DIR}/test_config.cpp
)

target_link_libraries(test_config_exe PRIVATE
  doctest::doctest
)

target_include_directories(test_config_exe PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

# Enable testing
enable_testing()

# Register tests
add_test(NAME handlers_tests COMMAND test_handlers_exe)
add_test(NAME config_tests COMMAND test_config_exe)