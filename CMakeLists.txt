cmake_minimum_required(VERSION 3.21)

project(software-renderer
  VERSION 0.1.0
  DESCRIPTION "CPU software renderer"
  LANGUAGES CXX)

function(sr_set_warnings target)
  set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endfunction()

add_library(renderer_core STATIC
  src/platform/window.cpp
  src/render/clipper.cpp
  src/render/framebuffer.cpp
  src/render/mesh.cpp
  src/render/rasterizer.cpp
  src/render/raytracer.cpp
  src/render/texture.cpp
)
target_include_directories(renderer_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(renderer_core PUBLIC cxx_std_20)
sr_set_warnings(renderer_core)

find_package(SDL2 CONFIG QUIET)
find_package(SDL2_image CONFIG QUIET)
find_package(Threads REQUIRED)
target_link_libraries(renderer_core PUBLIC Threads::Threads)

if(TARGET SDL2::SDL2)
  target_link_libraries(renderer_core PUBLIC SDL2::SDL2)
else()
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
  target_link_libraries(renderer_core PUBLIC PkgConfig::SDL2)
endif()

if(TARGET SDL2_image::SDL2_image)
  target_link_libraries(renderer_core PUBLIC SDL2_image::SDL2_image)
elseif(TARGET SDL2_image)
  target_link_libraries(renderer_core PUBLIC SDL2_image)
else()
  pkg_check_modules(SDL2_IMAGE REQUIRED IMPORTED_TARGET SDL2_image)
  target_link_libraries(renderer_core PUBLIC PkgConfig::SDL2_IMAGE)
endif()

add_executable(software-renderer src/main.cpp)
target_link_libraries(software-renderer PRIVATE renderer_core)
sr_set_warnings(software-renderer)

add_executable(renderer_benchmarks benchmarks/renderer_benchmarks.cpp)
target_link_libraries(renderer_benchmarks PRIVATE renderer_core)
sr_set_warnings(renderer_benchmarks)

include(CTest)

if(BUILD_TESTING)
  add_executable(renderer_tests tests/renderer_tests.cpp)
  target_link_libraries(renderer_tests PRIVATE renderer_core)
  sr_set_warnings(renderer_tests)

  add_test(NAME unit COMMAND renderer_tests)
endif()
