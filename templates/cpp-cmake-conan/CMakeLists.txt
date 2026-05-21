cmake_minimum_required(VERSION 3.21)
project(myapp VERSION 1.0.0 LANGUAGES CXX)

# Require C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for IDEs and tooling
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Include policies
include(GNUInstallDirs)
include(CTest)

# ============================================================================
# Compiler Warnings
# ============================================================================
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Wno-unused-command-line-argument)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(/W4 /permissive- /Zc:wchar_t)
endif()

# ============================================================================
# Sanitizers (enabled via preset)
# ============================================================================
if(ENABLE_ASAN)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()

if(ENABLE_UBSAN)
    add_compile_options(-fsanitize=undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=undefined)
endif()

# ============================================================================
# Dependencies via Conan
# ============================================================================
# nlohmann_json, spdlog, catch2 are fetched via Conan
# This file is processed by Conan but the project uses find_package() afterwards
# Conan generates CMake wrapper files that set up the dependencies.

find_package(nlohmann_json 3.10.5 REQUIRED)
find_package(spdlog 1.12.0 REQUIRED)
find_package(Catch2 3.4.0 REQUIRED)

# ============================================================================
# Library: myapp_core
# ============================================================================
add_library(mylib src/mylib.cpp)
target_compile_features(mylib PUBLIC cxx_std_20)
target_include_directories(mylib PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# ============================================================================
# Executable
# ============================================================================
add_executable(myapp src/main.cpp)
target_link_libraries(myapp PRIVATE mylib nlohmann_json::nlohmann_json spdlog::spdlog)
target_compile_features(myapp PUBLIC cxx_std_20)

# ============================================================================
# Testing
# ============================================================================
# Catch2 discoverable tests
enable_testing()

add_executable(test_mylib tests/test_mylib.cpp)
target_link_libraries(test_mylib PRIVATE mylib Catch2::Catch2 Catch2::Catch2WithMain)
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

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# ============================================================================
# CPack configuration
# ============================================================================
set(CPACK_PACKAGE_NAME "myapp")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "A C++20 project using CMake and Conan")
set(CPACK_LICENSE_FILES LICENSE)

include(CPack)