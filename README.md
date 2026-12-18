# software-renderer

## Contents

- [Requirements](#requirements)
- [Contribution](#contribution)
  - [Options](#options)
- [Project files](#project-files)
- [Next steps](#next-steps)
- [License](#license)

A C++20 software renderer that draws on the CPU and presents its framebuffer in an SDL2 window.

The project includes:

- CMake build with warnings enabled
- Vector and matrix math primitives (`Vec2`, `Vec3`, `Vec4`, `Mat4`)
- Model, view, and perspective projection transforms with a right-handed `Camera`
- Homogeneous clip-space clipping against all six camera view-volume planes
- Vertex and triangle geometry types with right-handed, counter-clockwise
  front-face conventions and per-vertex linear RGB colors
- Framebuffer-space triangle rasterization with consistent shared-edge coverage
- 32-bit RGBA framebuffer with a depth buffer for near-over-far triangle drawing
- Screen-linear depth and perspective-correct interpolation for rasterized attributes
- Optional back-face culling using the counter-clockwise front-face convention
- Tile-based rasterization across worker threads
- Selectable CPU ray tracing with BVH triangle intersections and hard shadows
- A standalone benchmark comparing serial and tiled rasterization
- Per-vertex normals with ambient and directional diffuse lighting
- Perspective-correct texture coordinates and a clamped nearest-neighbor sampler
- Wavefront OBJ loading for positions, texture coordinates, normals, and polygon faces
- OBJ vertex colors, MTL diffuse colors, and per-triangle material assignments
- PNG and JPEG diffuse textures loaded through SDL2_image and sampled with OBJ texture coordinates
- Keyboard camera movement through a small rendered 3D scene
- Right-button mouse look with captured relative motion and Shift+scroll field-of-view zoom
- Resizable SDL2 window with the framebuffer and camera viewport kept in sync
- Unit tests for math, geometry, OBJ loading, framebuffer, clipping, depth, interpolation, lighting, textures, and tiled output

The app loads and renders a Wavefront OBJ mesh in its authored coordinates, and updates the camera from keyboard input. Press `R` to reload the OBJ, its MTL files, and referenced textures from disk.

## Requirements

- CMake 3.21 or newer
- A C++20 compiler
- SDL2 and SDL2_image

## Contribution

From the repository root, configure, build, test, and launch the app with:

```sh
cmake --preset default
cmake --build --preset default --parallel 2
ctest --preset default
./build/renderer_benchmarks
./build/software-renderer --model path/to/mesh.obj
./build/software-renderer --help
```

The [default preset](CMakePresets.json) configures a Release build in `build/`.
CMake incrementally rebuilds targets affected by changes. CTest runs the test
executables after they have been built; it does not compile them. For the full
Git, contribution, and validation workflow, see [CONTRIBUTION.md](CONTRIBUTION.md)
and [AGENTS.md](AGENTS.md). To use a custom configuration or generator, pass
the corresponding options to CMake directly.

The benchmark uses a deterministic 960x540 workload and reports average frame
time and submitted triangles per second for serial and tiled rendering. Adjust
the workload with `./build/renderer_benchmarks --triangles 2000 --iterations 20`.
Benchmark results depend on the machine and current system load.

### Options

| Flag | Description |
| --- | --- |
| `--model <path>` | Wavefront OBJ mesh to view (exactly one of `--model` or `--molecule`) |
| `--molecule <path>` | PDB or XYZ molecule to view; planned, not parsed yet (tasks 34 and 42), so `--model` is still required |
| `--raytrace` | Use CPU ray tracing instead of tiled rasterization |
| `--width <pixels>` | Framebuffer width (default `960`) |
| `--height <pixels>` | Framebuffer height (default `540`) |
| `--frames <count>` | Stop after N frames; `0` runs until the window closes |
| `--help` | Show usage |

SDL2 is required at configure time. If the program cannot open a window, it
prints an error and exits.

The viewer keeps OBJ vertex positions in the coordinates stored in the file and
does not recenter or rescale an OBJ mesh. Framing a molecule loaded with
`--molecule` to its bounding box on load, and scaling movement speed with the
size of the loaded scene, are both planned for task 36. Use W/S to move forward
and backward, A/D to strafe, and Q/E to move down and up. Movement speed is
scaled by frame time; Escape closes the window. Pass `--raytrace` to use the CPU
ray tracer.
Resize the window to update the framebuffer
dimensions and camera aspect ratio.
Hold the right mouse button to look around; release it to return the pointer. Hold Shift
while scrolling to zoom the camera's field of view.

## Project files

- Build configuration: [CMakeLists.txt](CMakeLists.txt) defines the targets and
  dependencies; [CMakePresets.json](CMakePresets.json) defines the default
  Release preset.
- Application: [src/main.cpp](src/main.cpp) handles command-line options,
  renders the camera-controlled scene, and runs the frame loop.
- Core math: [src/core/math.h](src/core/math.h) contains vector and matrix
  types and model transforms; [src/render/camera.h](src/render/camera.h)
  provides camera view and projection matrices.
- Platform: [src/platform/window.h](src/platform/window.h) and
  [src/platform/window.cpp](src/platform/window.cpp) wrap SDL2 window creation,
  events, and framebuffer presentation.
- Rendering: [src/render/framebuffer.h](src/render/framebuffer.h) and
  [src/render/framebuffer.cpp](src/render/framebuffer.cpp) implement the color
  and depth buffers; [src/render/geometry.h](src/render/geometry.h) defines
  vertices and triangles. [src/render/rasterizer.h](src/render/rasterizer.h) and
  [src/render/rasterizer.cpp](src/render/rasterizer.cpp) rasterize
  framebuffer-space triangles; [src/render/clipper.h](src/render/clipper.h)
  clips homogeneous clip-space triangles to the camera view volume.
- Mesh loading: [src/render/mesh.h](src/render/mesh.h) and
  [src/render/mesh.cpp](src/render/mesh.cpp) load and triangulate Wavefront OBJ
  meshes, including optional vertex colors and MTL diffuse colors referenced by
  `mtllib`, diffuse maps referenced by `map_Kd`, and per-face material assignments;
  the viewer combines vertex and material colors and samples diffuse textures.
- Tests: [tests/renderer_tests.cpp](tests/renderer_tests.cpp) covers math,
  framebuffer, geometry, clipper, and rasterizer behavior.
- Project guidance: [CONTRIBUTION.md](CONTRIBUTION.md) describes the
  contribution workflow, [AGENTS.md](AGENTS.md) has the repository instructions,
  and [ROADMAP.md](ROADMAP.md) tracks planned renderer work.
- Other project files: [LICENSE](LICENSE) contains the MIT license,
  [.clang-format](.clang-format) sets C++ formatting, and
  [.gitignore](.gitignore) lists generated and local files to ignore.

## Next steps

The planned tasks and their completion status are listed in
[ROADMAP.md](ROADMAP.md). A `✓` after a task's number means it is done.

## License

MIT; see [LICENSE](LICENSE).
