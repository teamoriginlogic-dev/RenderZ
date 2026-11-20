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

option(SR_WITH_SDL2 "Build the SDL2 window backend" ON)

function(sr_set_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endfunction()

add_library(renderer_core STATIC
  src/platform/window.cpp
  src/render/framebuffer.cpp
)
target_include_directories(renderer_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
sr_set_warnings(renderer_core)

if(SR_WITH_SDL2)
  find_package(SDL2 QUIET)
  if(SDL2_FOUND)
    target_link_libraries(renderer_core PUBLIC SDL2::SDL2)
    target_compile_definitions(renderer_core PUBLIC SR_WITH_SDL2=1)
  else()
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
      pkg_check_modules(SDL2_PC QUIET sdl2)
    endif()
    if(SDL2_PC_FOUND)
      target_include_directories(renderer_core PUBLIC ${SDL2_PC_INCLUDE_DIRS})
      target_link_directories(renderer_core PUBLIC ${SDL2_PC_LIBRARY_DIRS})
      target_link_libraries(renderer_core PUBLIC ${SDL2_PC_LIBRARIES})
      target_compile_definitions(renderer_core PUBLIC SR_WITH_SDL2=1)
    else()
      message(STATUS "SDL2 not found; building the headless-only binary")
    endif()
  endif()
endif()

add_executable(software-renderer src/main.cpp)
target_link_libraries(software-renderer PRIVATE renderer_core)
sr_set_warnings(software-renderer)

include(CTest)

if(BUILD_TESTING)
  add_executable(renderer_tests tests/renderer_tests.cpp)
  target_link_libraries(renderer_tests PRIVATE renderer_core)
  sr_set_warnings(renderer_tests)

  add_test(NAME unit COMMAND renderer_tests)

  add_test(NAME headless_render
    COMMAND software-renderer --headless --frames 1
            --output ${CMAKE_CURRENT_BINARY_DIR}/smoke.ppm)

  add_test(NAME headless_output
    COMMAND ${CMAKE_COMMAND}
            -DPPM=${CMAKE_CURRENT_BINARY_DIR}/smoke.ppm
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_ppm.cmake)
  set_tests_properties(headless_output PROPERTIES DEPENDS headless_render)
endif()
