cmake_minimum_required(VERSION 3.21)
project(cpp-cli LANGUAGES CXX)

# C++ standard policy
# C++20 is the stable default.
# C++23 is opt-in via CMAKE_CXX_STANDARD=23 (must pass explicitly).
# C++26 is EXPERIMENTAL — do not use as default; requires manual opt-in.

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Parse CMAKE_CXX_STANDARD to detect experimental C++26
if(CMAKE_CXX_STANDARD GREATER 23)
    message(AUTHOR_WARNING "C++${CMAKE_CXX_STANDARD} is marked EXPERIMENTAL. "
        "This configuration is not officially supported for production use.")
endif()

# ---- Options ----
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(ENABLE_TSAN "Enable ThreadSanitizer" OFF)
option(ENABLE_CLANG_TIDY "Run clang-tidy during build" OFF)

# ---- Compiler flags ----
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    # Aggressive warnings for GCC/Clang
    add_compile_options(
        -Wall -Wextra -Werror
        -Wpedantic
        -Wconversion
        -Wsign-conversion
        -Wold-style-cast
        -Wnoexcept
        -frtti
    )

    # Stack protector
    add_compile_options(-fstack-protector-strong)

    # Sanitizers
    if(ENABLE_ASAN)
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address)
    endif()
    if(ENABLE_UBSAN)
        add_compile_options(-fsanitize=undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=undefined)
    endif()
    if(ENABLE_TSAN)
        add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
        add_link_options(-fsanitize=thread)
    endif()
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    # MSVC warnings
    add_compile_options(
        /W4
        /WX
        /permissive-
        /Zc:__cplusplus
        /Zc:preprocessor
    )
    if(ENABLE_ASAN)
        add_compile_options(/fsanitize=address)
        add_link_options(/fsanitize=address)
    endif()
    if(ENABLE_UBSAN)
        add_compile_options(/fsanitize=undefined)
        add_link_options(/fsanitize=undefined)
    endif()
endif()

# ---- Generate compile_commands.json ----
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- Target ----
add_executable(cpp-cli
    src/main.cpp
    src/cli.cpp
    src/version.cpp
)

target_include_directories(cpp-cli PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ---- Install ----
include(GNUInstallDirs)
install(TARGETS cpp-cli DESTINATION bin)

# ---- Testing ----
option(BUILD_TESTING "Build tests" ON)
if(BUILD_TESTING)
    enable_testing()
    find_package(Catch2 3 CONFIG QUIET)
    if(Catch2_FOUND)
        add_executable(cpp-cli-tests
            tests/test_cli.cpp
            src/cli.cpp
            src/version.cpp
        )
        target_link_libraries(cpp-cli-tests PRIVATE Catch2::Catch2)
        target_include_directories(cpp-cli-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_compile_features(cpp-cli-tests PRIVATE cxx_std_20)
        add_test(NAME cli-tests COMMAND cpp-cli-tests)
    endif()
endif()