cmake_minimum_required(VERSION 3.16)

project(GenericCryptanalyzer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The search is CPU-bound; default to an optimised build unless told otherwise
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Only header-only Boost libraries are used (dynamic_bitset, asio, bind, and the
# header-only variant of Boost.Test), so no compiled components are required.
find_package(Boost 1.70 CONFIG REQUIRED)
find_package(Threads REQUIRED)

# Library
file(GLOB_RECURSE LIB_SOURCES CONFIGURE_DEPENDS "src/*.cpp" "src/*.h")
add_library(GenericCryptanalyzerLib ${LIB_SOURCES})

# `src/` serves includes such as <box/sbox.h>; the project root serves
# includes such as <src/helpers/helpers.h> and <examples/des_boxes.h>.
target_include_directories(GenericCryptanalyzerLib PUBLIC
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}
)
target_link_libraries(GenericCryptanalyzerLib PUBLIC Boost::headers Threads::Threads)

# Tests: one executable per file in tests/
enable_testing()
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "tests/*.cpp")
foreach(test_src ${TEST_SOURCES})
    get_filename_component(test_name ${test_src} NAME_WE)
    add_executable(${test_name} ${test_src})
    target_link_libraries(${test_name} PRIVATE GenericCryptanalyzerLib)
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

# Examples: one executable per .cpp file in examples/
file(GLOB EXAMPLE_SOURCES CONFIGURE_DEPENDS "examples/*.cpp")
foreach(example_src ${EXAMPLE_SOURCES})
    get_filename_component(example_name ${example_src} NAME_WE)
    add_executable(${example_name} ${example_src})
    target_link_libraries(${example_name} PRIVATE GenericCryptanalyzerLib)
endforeach()
