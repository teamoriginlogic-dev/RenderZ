cmake_minimum_required(VERSION 3.20)

project(software-renderer
  VERSION 0.1.0
  DESCRIPTION "CPU software renderer"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Single-config generators default to Release.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

function(sr_set_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endfunction()

add_library(renderer_core STATIC
  src/render/framebuffer.cpp
)
target_include_directories(renderer_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
sr_set_warnings(renderer_core)

add_executable(software-renderer src/main.cpp)
target_link_libraries(software-renderer PRIVATE renderer_core)
sr_set_warnings(software-renderer)

include(CTest)

if(BUILD_TESTING)
  add_executable(renderer_tests tests/renderer_tests.cpp)
  target_link_libraries(renderer_tests PRIVATE renderer_core)
  sr_set_warnings(renderer_tests)

  add_test(NAME unit COMMAND renderer_tests)
endif()
