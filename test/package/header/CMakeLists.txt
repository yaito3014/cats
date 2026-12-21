cmake_minimum_required(VERSION 3.24)

project(yk_cats_package_header_test LANGUAGES CXX)

# 0.0 rather than the exact version, so that the CPS package must declare
# its compatible versions.
find_package(yk_cats 0.0 REQUIRED)

include(${CMAKE_CURRENT_LIST_DIR}/../check_config.cmake)

add_executable(yk_cats_package_header_test main.cpp)
target_link_libraries(yk_cats_package_header_test PRIVATE yk_cats::yk_cats)

enable_testing()
add_test(NAME yk_cats_package_header_test COMMAND yk_cats_package_header_test)
