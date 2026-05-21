cmake_minimum_required(VERSION 3.21)
project(mylib LANGUAGES CXX VERSION 1.0.0)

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

# ---- Version info for shared library ----
set(MYLIB_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(MYLIB_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(MYLIB_VERSION_PATCH ${PROJECT_VERSION_PATCH})
set(MYLIB_SOVERSION 1)

# ---- Options ----
option(BUILD_SHARED_LIBS "Build shared library" ON)
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(ENABLE_CLANG_TIDY "Run clang-tidy during build" OFF)

# ---- Symbol visibility (hidden by default) ----
if(BUILD_SHARED_LIBS)
    set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS OFF)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

    # Enable symbol visibility on GCC/Clang
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        set(CMAKE_CXX_VISIBILITY_PRESET hidden)
        set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
    endif()
endif()

# ---- Compiler flags ----
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(
        -Wall -Wextra -Werror
        -Wpedantic
        -Wconversion
        -Wsign-conversion
        -Wold-style-cast
        -fvisibility=hidden
    )

    if(ENABLE_ASAN)
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address)
    endif()
    if(ENABLE_UBSAN)
        add_compile_options(-fsanitize=undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=undefined)
    endif()
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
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

# ---- Library target ----
set(PUBLIC_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/include/mylib/mylib.hpp
)

set(SOURCE_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/mylib.cpp
)

add_library(mylib
    ${SOURCE_FILES}
    ${PUBLIC_HEADERS}
)

target_include_directories(mylib
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

set_target_properties(mylib PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${MYLIB_SOVERSION}
    PUBLIC_HEADER "${PUBLIC_HEADERS}"
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)

# ---- DLL export macros ----
target_compile_definitions(mylib PRIVATE MYLIB_EXPORTS)
if(BUILD_SHARED_LIBS AND WIN32)
    target_compile_definitions(mylib PUBLIC MYLIB_DLL)
endif()

# ---- Install ----
include(GNUInstallDirs)
install(TARGETS mylib
    EXPORT mylib-targets
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    PUBLIC_HEADER DESTINATION include/mylib
)

install(EXPORT mylib-targets
    FILE mylib-targets.cmake
    NAMESPACE mylib::
    DESTINATION lib/cmake/mylib
)

# ---- Testing ----
option(BUILD_TESTING "Build tests" ON)
if(BUILD_TESTING)
    enable_testing()
    find_package(Catch2 3 CONFIG QUIET)
    if(Catch2_FOUND)
        add_executable(mylib-tests
            tests/test_mylib.cpp
            src/mylib.cpp
        )
        target_link_libraries(mylib-tests PRIVATE Catch2::Catch2)
        target_compile_features(mylib-tests PRIVATE cxx_std_20)
        add_test(NAME mylib-tests COMMAND mylib-tests)
    endif()

    # ---- Build test — verifies the library can be linked ----
    add_executable(mylib-test-build
        tests/test_mylib.cpp
    )
    target_link_libraries(mylib-test-build PRIVATE mylib)
    target_compile_features(mylib-test-build PRIVATE cxx_std_20)
endif()