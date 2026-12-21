# Installs yk_cats to a temporary prefix, then builds and runs the consumer
# projects next to this script against it with the CMake running the script:
#
#   cmake -D CPP_CI_PACKAGE_TEST_DIR=<dir> [-D YK_CATS_MODULE=ON]
#         [-D "CPP_CI_PACKAGE_TEST_CMAKE_ARGS=-G;Ninja;-DCMAKE_CXX_COMPILER=clang++"]
#         -P test/package/run.cmake
#
# CPP_CI_PACKAGE_TEST_CMAKE_ARGS is passed to every configure step. The CPP_CI_
# names are those yaito3014/cpp-ci's package-test job passes.

cmake_minimum_required(VERSION 3.24)

if(NOT CPP_CI_PACKAGE_TEST_DIR)
    message(FATAL_ERROR "set CPP_CI_PACKAGE_TEST_DIR to a scratch directory")
endif()
if(NOT DEFINED YK_CATS_MODULE)
    set(YK_CATS_MODULE OFF)
endif()

get_filename_component(yk_cats_source_dir "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
get_filename_component(yk_cats_test_dir "${CPP_CI_PACKAGE_TEST_DIR}" ABSOLUTE)
set(yk_cats_prefix "${yk_cats_test_dir}/prefix")

# The directory is emptied first, so it must be empty or left by an earlier run.
set(yk_cats_test_dir_marker "${yk_cats_test_dir}/.yk_cats_package_test")
file(GLOB yk_cats_test_dir_entries LIST_DIRECTORIES true "${yk_cats_test_dir}/*" "${yk_cats_test_dir}/.*")
if(yk_cats_test_dir_entries AND NOT EXISTS "${yk_cats_test_dir_marker}")
    message(FATAL_ERROR "CPP_CI_PACKAGE_TEST_DIR is not empty and was not made by this script: ${yk_cats_test_dir}")
endif()
file(REMOVE_RECURSE "${yk_cats_test_dir}")
file(WRITE "${yk_cats_test_dir_marker}" "")

function(yk_cats_package_test_run)
    execute_process(COMMAND ${ARGN} COMMAND_ERROR_IS_FATAL ANY)
endfunction()

yk_cats_package_test_run(
    "${CMAKE_COMMAND}" -S "${yk_cats_source_dir}" -B "${yk_cats_test_dir}/yk_cats"
    ${CPP_CI_PACKAGE_TEST_CMAKE_ARGS}
    -DCMAKE_BUILD_TYPE=Release
    "-DCMAKE_INSTALL_PREFIX=${yk_cats_prefix}"
    -DYK_CATS_BUILD_TESTING=OFF
    -DYK_CATS_INSTALL=ON
    "-DYK_CATS_MODULE=${YK_CATS_MODULE}"
)
yk_cats_package_test_run("${CMAKE_COMMAND}" --build "${yk_cats_test_dir}/yk_cats" --config Release)
yk_cats_package_test_run("${CMAKE_COMMAND}" --install "${yk_cats_test_dir}/yk_cats" --config Release)

set(yk_cats_consumers header)
if(YK_CATS_MODULE)
    list(APPEND yk_cats_consumers module)
endif()

foreach(consumer IN LISTS yk_cats_consumers)
    set(consumer_binary_dir "${yk_cats_test_dir}/${consumer}")
    yk_cats_package_test_run(
        "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}/${consumer}" -B "${consumer_binary_dir}"
        ${CPP_CI_PACKAGE_TEST_CMAKE_ARGS}
        -DCMAKE_BUILD_TYPE=Release
        "-DCMAKE_PREFIX_PATH=${yk_cats_prefix}"
    )
    yk_cats_package_test_run("${CMAKE_COMMAND}" --build "${consumer_binary_dir}" --config Release)
    get_filename_component(cmake_bin_dir "${CMAKE_COMMAND}" DIRECTORY)
    yk_cats_package_test_run(
        "${cmake_bin_dir}/ctest" --test-dir "${consumer_binary_dir}" -C Release --output-on-failure --no-tests=error
    )
endforeach()

message(STATUS "yk_cats package test passed: ${yk_cats_consumers}")
