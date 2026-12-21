# find_package only tends to prefer the CPS file, so check which file it read.
if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.3)
    set(yk_cats_expected_config yk_cats.cps)
else()
    set(yk_cats_expected_config yk_cats-config.cmake)
endif()
get_filename_component(yk_cats_found_config "${yk_cats_CONFIG}" NAME)
if(NOT yk_cats_found_config STREQUAL yk_cats_expected_config)
    message(
        FATAL_ERROR
        "yk_cats was found through ${yk_cats_CONFIG}, expected ${yk_cats_expected_config}"
    )
endif()
