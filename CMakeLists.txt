cmake_minimum_required(VERSION 3.24)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    if(NOT DEFINED CMAKE_PROJECT_TOP_LEVEL_INCLUDES)
        set(CMAKE_PROJECT_TOP_LEVEL_INCLUDES
            "${CMAKE_CURRENT_LIST_DIR}/cmake/dependencies.cmake"
        )
    endif()
endif()

project(yk_cats VERSION 0.0.1 LANGUAGES CXX)

add_library(yk_cats INTERFACE)

target_compile_features(yk_cats INTERFACE cxx_std_11)

file(GLOB_RECURSE YK_CATS_PUBLIC_HEADERS CONFIGURE_DEPENDS include/*.hpp)

target_sources(
    yk_cats
    INTERFACE
        FILE_SET yk_cats_public_headers
            TYPE HEADERS
            BASE_DIRS include
            FILES ${YK_CATS_PUBLIC_HEADERS}
)

add_library(yk_cats::yk_cats ALIAS yk_cats)

option(
    YK_CATS_MODULE
    "build the yk.cats named module (needs C++20, CMake 3.28 and the Ninja or Visual Studio generator)"
    OFF
)
if(YK_CATS_MODULE)
    if(CMAKE_VERSION VERSION_LESS 3.28)
        message(FATAL_ERROR "YK_CATS_MODULE needs CMake 3.28 or newer")
    endif()
    # A separate target because the module interface unit must be compiled,
    # while yk_cats stays a header-only C++11 library.
    add_library(yk_cats_module STATIC)
    target_sources(
        yk_cats_module
        PUBLIC
            FILE_SET CXX_MODULES
                BASE_DIRS modules
                FILES modules/yk.cats.cppm
    )
    target_link_libraries(yk_cats_module PUBLIC yk_cats)
    # yk_cats supplies this path when building yk.cats here, but CMake 3.28
    # exports it to an installed module's consumers only from the module
    # target's own include directories.
    include(GNUInstallDirs)
    target_include_directories(
        yk_cats_module
        PRIVATE
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    target_compile_features(yk_cats_module PUBLIC cxx_std_20)
    set_target_properties(yk_cats_module PROPERTIES EXPORT_NAME module)
    add_library(yk_cats::module ALIAS yk_cats_module)
endif()

option(YK_CATS_BUILD_TESTING "build test" ${PROJECT_IS_TOP_LEVEL})
if(YK_CATS_BUILD_TESTING)
    enable_testing()
    add_subdirectory(test)
endif()

option(
    YK_CATS_INSTALL
    "generate install rules for yk_cats"
    ${PROJECT_IS_TOP_LEVEL}
)

if(YK_CATS_INSTALL)
    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)

    set(YK_CATS_INSTALL_CMAKEDIR ${CMAKE_INSTALL_LIBDIR}/cmake/yk_cats)

    install(
        TARGETS yk_cats
        EXPORT yk_cats-targets
        FILE_SET yk_cats_public_headers DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    set(YK_CATS_EXPORT_MODULE_ARGS)
    if(TARGET yk_cats_module)
        # The interface unit is installed as source: BMIs depend on the
        # compiler and its flags, so each consumer builds yk.cats itself.
        install(
            TARGETS yk_cats_module
            EXPORT yk_cats-targets
            ARCHIVE
            FILE_SET CXX_MODULES
                DESTINATION ${YK_CATS_INSTALL_CMAKEDIR}/modules
        )
        set(YK_CATS_EXPORT_MODULE_ARGS CXX_MODULES_DIRECTORY cxx-modules)
    endif()

    install(
        EXPORT yk_cats-targets
        FILE yk_cats-targets.cmake
        NAMESPACE yk_cats::
        DESTINATION ${YK_CATS_INSTALL_CMAKEDIR}
        ${YK_CATS_EXPORT_MODULE_ARGS}
    )

    configure_package_config_file(
        cmake/yk_cats-config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/yk_cats-config.cmake
        INSTALL_DESTINATION ${YK_CATS_INSTALL_CMAKEDIR}
    )

    # Before 1.0, a minor release may break compatibility.
    if(PROJECT_VERSION_MAJOR EQUAL 0)
        set(YK_CATS_COMPATIBILITY SameMinorVersion)
        set(YK_CATS_COMPAT_VERSION
            ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
        )
    else()
        set(YK_CATS_COMPATIBILITY SameMajorVersion)
        set(YK_CATS_COMPAT_VERSION ${PROJECT_VERSION_MAJOR}.0)
    endif()

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/yk_cats-config-version.cmake
        COMPATIBILITY ${YK_CATS_COMPATIBILITY}
        ARCH_INDEPENDENT
    )

    install(
        FILES
            ${CMAKE_CURRENT_BINARY_DIR}/yk_cats-config.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/yk_cats-config-version.cmake
        DESTINATION ${YK_CATS_INSTALL_CMAKEDIR}
    )

    if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.3)
        install(
            PACKAGE_INFO yk_cats
            EXPORT yk_cats-targets
            VERSION ${PROJECT_VERSION}
            COMPAT_VERSION ${YK_CATS_COMPAT_VERSION}
            ${YK_CATS_EXPORT_MODULE_ARGS}
        )
    endif()
endif()
