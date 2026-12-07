option(YK_CATS_CI "for CI" OFF)

set(CMAKE_COLOR_DIAGNOSTICS ${YK_CATS_CI})

if(DEFINED CMAKE_CXX_STANDARD)
    set(YK_CATS_CXX_STANDARD ${CMAKE_CXX_STANDARD})
else()
    set(YK_CATS_CXX_STANDARD 11)
endif()

if(YK_CATS_CXX_STANDARD LESS 14)
    set(YK_CATS_CATCH2_MAJOR_VERSION 2)
else()
    set(YK_CATS_CATCH2_MAJOR_VERSION 3)
endif()

find_package(Catch2 ${YK_CATS_CATCH2_MAJOR_VERSION} REQUIRED)

# A compile feature is only a minimum, so without CXX_STANDARD the tests would
# build with the compiler's default standard (e.g. C++17 for GCC 15).
function(yk_cats_pin_cxx_standard target_name)
    set_target_properties(
        ${target_name}
        PROPERTIES
            CXX_STANDARD ${YK_CATS_CXX_STANDARD}
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
    )
endfunction()

if(TARGET Catch2WithMain)
    yk_cats_pin_cxx_standard(Catch2WithMain)
endif()

# Clang 21 and GCC 14 reject importing a module built with GNU extensions into
# a translation unit built without them.
if(TARGET yk_cats_module AND NOT YK_CATS_CXX_STANDARD LESS 20)
    yk_cats_pin_cxx_standard(yk_cats_module)
endif()

function(yk_cats_add_test_suite cxx_version)
    set(target_name yk_cats_cxx${cxx_version}_test)
    add_executable(${target_name} ${ARGN})
    yk_cats_pin_cxx_standard(${target_name})
    target_compile_features(${target_name} PRIVATE cxx_std_${cxx_version})
    target_compile_definitions(
        ${target_name}
        PRIVATE YK_CATS_CATCH2_MAJOR_VERSION=${YK_CATS_CATCH2_MAJOR_VERSION}
    )
    target_link_libraries(
        ${target_name}
        PRIVATE yk::cats Catch2::Catch2WithMain
    )
    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()

# The same sources again through `import yk.cats;` instead of the headers, for
# sources that do not use detail:: internals, which the module does not export.
# The module needs C++20, so below it the tests would not run at the selected
# standard. The sources import yk.cats after every #include: GCC 16 and Clang
# with libc++ fail on std headers included after importing a module that
# includes them.
function(yk_cats_add_module_test_suite cxx_version)
    if(NOT TARGET yk_cats_module OR YK_CATS_CXX_STANDARD LESS 20)
        return()
    endif()
    set(target_name yk_cats_cxx${cxx_version}_module_test)
    add_executable(${target_name} ${ARGN})
    yk_cats_pin_cxx_standard(${target_name})
    target_compile_definitions(
        ${target_name}
        PRIVATE
            YK_CATS_TEST_MODULE
            YK_CATS_CATCH2_MAJOR_VERSION=${YK_CATS_CATCH2_MAJOR_VERSION}
    )
    # CMP0155 is OLD under cmake_minimum_required(VERSION 3.24), so sources
    # outside a CXX_MODULES file set are not scanned for imports by default.
    set_target_properties(${target_name} PROPERTIES CXX_SCAN_FOR_MODULES ON)
    target_link_libraries(
        ${target_name}
        PRIVATE yk::cats_module Catch2::Catch2WithMain
    )
    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()

# Expects compiling source with the given definition to fail with a
# diagnostic matching regex. The target is built by the test, not by the
# build itself.
function(yk_cats_add_compile_fail_test cxx_version name source definition regex)
    set(target_name yk_cats_cxx${cxx_version}_${name})
    add_library(${target_name} OBJECT EXCLUDE_FROM_ALL ${source})
    yk_cats_pin_cxx_standard(${target_name})
    target_compile_features(${target_name} PRIVATE cxx_std_${cxx_version})
    target_compile_definitions(${target_name} PRIVATE ${definition})
    target_link_libraries(${target_name} PRIVATE yk::cats)
    add_test(
        NAME ${target_name}
        COMMAND
            ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ${target_name}
            --config $<CONFIG>
    )
    # Concurrent builds of one build tree can corrupt the build tool's state.
    set_tests_properties(
        ${target_name}
        PROPERTIES
            PASS_REGULAR_EXPRESSION "${regex}"
            RESOURCE_LOCK yk_cats_build_tree
    )
endfunction()

# test/cxxNN holds the tests that require C++NN; build every suite up to the
# selected standard.
foreach(cxx_version IN ITEMS 11 14 17 20 23 26)
    if(cxx_version GREATER YK_CATS_CXX_STANDARD)
        break()
    endif()
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/cxx${cxx_version})
        add_subdirectory(cxx${cxx_version})
    endif()
endforeach()
