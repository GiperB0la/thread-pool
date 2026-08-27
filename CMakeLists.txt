cmake_minimum_required(VERSION 3.16)

project(
    thread_pool
    VERSION 1.0.0
    DESCRIPTION "A lightweight C++20 thread pool library"
    LANGUAGES CXX
)

# ------------------------------------------------------------------------------
# Options
# ------------------------------------------------------------------------------

option(THREAD_POOL_BUILD_TESTS "Build thread_pool tests" ON)
option(THREAD_POOL_BUILD_EXAMPLES "Build thread_pool examples" ON)
option(THREAD_POOL_INSTALL "Install thread_pool library" ON)

# ------------------------------------------------------------------------------
# Library
# ------------------------------------------------------------------------------

add_library(thread_pool
    src/ThreadPool.cpp
)

add_library(thread_pool::thread_pool ALIAS thread_pool)

target_compile_features(thread_pool
    PUBLIC
        cxx_std_20
)

target_include_directories(thread_pool
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

set_target_properties(thread_pool PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    EXPORT_NAME thread_pool
)

# ------------------------------------------------------------------------------
# Warnings
# ------------------------------------------------------------------------------

if(MSVC)
    target_compile_options(thread_pool PRIVATE
        /W4
        /permissive-
    )
else()
    target_compile_options(thread_pool PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

# ------------------------------------------------------------------------------
# Tests
# ------------------------------------------------------------------------------

if(THREAD_POOL_BUILD_TESTS)

    enable_testing()

    include(FetchContent)

    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
    )

    # Prevent GoogleTest from overriding compiler/linker settings.
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

    FetchContent_MakeAvailable(googletest)

    add_executable(thread_pool_tests
        tests/ThreadPoolTests.cpp
    )

    target_link_libraries(thread_pool_tests
        PRIVATE
            thread_pool::thread_pool
            GTest::gtest_main
    )

    target_compile_features(thread_pool_tests
        PRIVATE
            cxx_std_20
    )

    include(GoogleTest)

    gtest_discover_tests(thread_pool_tests)

endif()

# ------------------------------------------------------------------------------
# Examples
# ------------------------------------------------------------------------------

if(THREAD_POOL_BUILD_EXAMPLES)

    add_executable(thread_pool_example
        examples/basic.cpp
    )

    target_link_libraries(thread_pool_example
        PRIVATE
            thread_pool::thread_pool
    )

    target_compile_features(thread_pool_example
        PRIVATE
            cxx_std_20
    )

endif()

# ------------------------------------------------------------------------------
# Installation
# ------------------------------------------------------------------------------

if(THREAD_POOL_INSTALL)

    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)

    install(
        TARGETS thread_pool
        EXPORT thread_poolTargets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(
        DIRECTORY include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    # --------------------------------------------------------------------------
    # CMake package
    # --------------------------------------------------------------------------

    install(
        EXPORT thread_poolTargets
        FILE thread_poolTargets.cmake
        NAMESPACE thread_pool::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/thread_pool
    )

    configure_package_config_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/thread_poolConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/thread_poolConfig.cmake
        INSTALL_DESTINATION
            ${CMAKE_INSTALL_LIBDIR}/cmake/thread_pool
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/thread_poolConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    install(
        FILES
            ${CMAKE_CURRENT_BINARY_DIR}/thread_poolConfig.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/thread_poolConfigVersion.cmake
        DESTINATION
            ${CMAKE_INSTALL_LIBDIR}/cmake/thread_pool
    )

endif()