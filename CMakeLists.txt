cmake_minimum_required(VERSION 3.25)
project(market_data_feed_handler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENABLE_ADDRESS_AND_UNDEFINED_SANITIZERS "Build everything with ASan and UBSan" OFF)

# Set before GoogleTest is added, so that it is instrumented too.
if(ENABLE_ADDRESS_AND_UNDEFINED_SANITIZERS)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
  URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
  SYSTEM)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_library(strict_compiler_warnings INTERFACE)
target_compile_options(strict_compiler_warnings INTERFACE
  -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror)

# Sources are globbed so that adding a file never means editing this one:
#   src/**/*.cpp             one library
#   apps/*.cpp, tools/*.cpp  one executable per file, named after the file
#   tests/**/*_test.cpp      one test executable per file, named after the file
# File names must therefore be unique across apps/, tools/ and tests/.

file(GLOB_RECURSE library_sources CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/*.cpp")
if(library_sources)
  add_library(market_data_feed STATIC ${library_sources})
  target_include_directories(market_data_feed PUBLIC "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(market_data_feed PRIVATE strict_compiler_warnings)
else()
  # A static library needs at least one source; until then src/ is header-only.
  add_library(market_data_feed INTERFACE)
  target_include_directories(market_data_feed INTERFACE "${PROJECT_SOURCE_DIR}/src")
endif()

file(GLOB executable_sources CONFIGURE_DEPENDS
  "${PROJECT_SOURCE_DIR}/apps/*.cpp" "${PROJECT_SOURCE_DIR}/tools/*.cpp")
foreach(executable_source IN LISTS executable_sources)
  cmake_path(GET executable_source STEM executable_name)
  add_executable(${executable_name} "${executable_source}")
  target_link_libraries(${executable_name} PRIVATE market_data_feed strict_compiler_warnings)
endforeach()

enable_testing()
include(GoogleTest)
file(GLOB_RECURSE test_sources CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/tests/*_test.cpp")
foreach(test_source IN LISTS test_sources)
  cmake_path(GET test_source STEM test_name)
  add_executable(${test_name} "${test_source}")
  target_link_libraries(${test_name} PRIVATE market_data_feed strict_compiler_warnings GTest::gtest_main)
  gtest_discover_tests(${test_name})
endforeach()
