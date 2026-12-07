cmake_minimum_required(VERSION 3.24)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    if(NOT DEFINED CMAKE_PROJECT_TOP_LEVEL_INCLUDES)
        set(CMAKE_PROJECT_TOP_LEVEL_INCLUDES
            "${CMAKE_CURRENT_LIST_DIR}/cmake/dependencies.cmake"
        )
    endif()
endif()

project(yk-cats VERSION 0.0.1 LANGUAGES CXX)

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

set_target_properties(yk_cats PROPERTIES EXPORT_NAME cats)
add_library(yk::cats ALIAS yk_cats)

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
    set_target_properties(yk_cats_module PROPERTIES EXPORT_NAME cats_module)
    add_library(yk::cats_module ALIAS yk_cats_module)
endif()

option(YK_CATS_BUILD_TESTING "build test" ${PROJECT_IS_TOP_LEVEL})
if(YK_CATS_BUILD_TESTING)
    enable_testing()
    add_subdirectory(test)
endif()

option(
    YK_CATS_INSTALL
    "generate install rules for yk-cats"
    ${PROJECT_IS_TOP_LEVEL}
)

if(YK_CATS_INSTALL)
    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)

    set(YK_CATS_INSTALL_CMAKEDIR ${CMAKE_INSTALL_LIBDIR}/cmake/yk-cats)

    install(
        TARGETS yk_cats
        EXPORT yk-cats-targets
        FILE_SET yk_cats_public_headers DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    set(YK_CATS_EXPORT_MODULE_ARGS)
    if(TARGET yk_cats_module)
        # The interface unit is installed as source: BMIs depend on the
        # compiler and its flags, so each consumer builds yk.cats itself.
        install(
            TARGETS yk_cats_module
            EXPORT yk-cats-targets
            ARCHIVE
            FILE_SET CXX_MODULES
                DESTINATION ${YK_CATS_INSTALL_CMAKEDIR}/modules
        )
        set(YK_CATS_EXPORT_MODULE_ARGS CXX_MODULES_DIRECTORY cxx-modules)
    endif()

    install(
        EXPORT yk-cats-targets
        FILE yk-cats-targets.cmake
        NAMESPACE yk::
        DESTINATION ${YK_CATS_INSTALL_CMAKEDIR}
        ${YK_CATS_EXPORT_MODULE_ARGS}
    )

    configure_package_config_file(
        cmake/yk-cats-config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/yk-cats-config.cmake
        INSTALL_DESTINATION ${YK_CATS_INSTALL_CMAKEDIR}
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/yk-cats-config-version.cmake
        COMPATIBILITY SameMajorVersion
        ARCH_INDEPENDENT
    )

    install(
        FILES
            ${CMAKE_CURRENT_BINARY_DIR}/yk-cats-config.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/yk-cats-config-version.cmake
        DESTINATION ${YK_CATS_INSTALL_CMAKEDIR}
    )
endif()
