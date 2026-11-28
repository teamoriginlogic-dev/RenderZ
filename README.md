# software-renderer

## Contents

- [Requirements](#requirements)
- [Contribution](#contribution)
  - [Options](#options)
- [Layout](#layout)
- [Next steps](#next-steps)
- [License](#license)

A C++20 project template for a graphics renderer that runs on the CPU.

It provides the scaffolding around the renderer itself:

- CMake build with warnings enabled
- Vector and matrix math primitives (`Vec2`, `Vec3`, `Vec4`, `Mat4`)
- Vertex and triangle geometry types with right-handed, counter-clockwise
  front-face conventions
- 32-bit RGBA framebuffer
- SDL2 window presentation
- Unit tests for the math, geometry, and framebuffer primitives

The renderer is intentionally not implemented yet. `renderFrame()` in
`src/main.cpp` draws a placeholder gradient so the frame loop and output
pipeline are visible end to end.

## Requirements

- CMake 3.21 or newer
- A C++20 compiler
- SDL2

## Contribution

From the repository root, configure, build, test, and launch the app with:

```sh
cmake --preset default
cmake --build --preset default --parallel
ctest --preset default
./build/software-renderer
```

The `default` preset configures a Release build in `build/`. CMake incrementally
rebuilds targets affected by changes. CTest runs the test executables after they
have been built; it does not compile them. To use a custom configuration or
generator, pass the corresponding options to CMake directly.

### Options

| Flag | Description |
| --- | --- |
| `--width <pixels>` | Framebuffer width (default `960`) |
| `--height <pixels>` | Framebuffer height (default `540`) |
| `--frames <count>` | Stop after N frames; `0` runs until the window closes |
| `--help` | Show usage |

SDL2 is required at configure time. If the program cannot open a window, it
prints an error and exits.

## Layout

```
src/core/math.h            vector and matrix types
src/render/framebuffer.*   color buffer
src/render/geometry.h      vertex and triangle types
src/platform/window.*      SDL2 window and texture blit
src/main.cpp               argument parsing and frame loop
tests/renderer_tests.cpp   unit tests
```

## Next steps

1. ✓ Add vertex and triangle geometry types with right-handed, counter-clockwise front-face conventions (`src/render/geometry.h`).
2. Add a triangle rasterizer under `src/render/` with consistent edge coverage.
3. Add a depth buffer and depth testing so nearer triangles hide farther ones.
4. Add model, view, and projection transforms with a `Camera` type.
5. Clip triangles against the camera view before rasterizing them.
6. Interpolate depth and vertex attributes correctly across rasterized triangles.
7. Add back-face culling to skip triangles facing away from the camera.
8. Add per-vertex colors and interpolate them across triangle surfaces.
9. Add surface normals and basic directional lighting.
10. Add texture coordinates and a simple texture sampler.
11. Load a basic mesh format such as Wavefront OBJ.
12. Add keyboard controls to move the camera through a scene.
13. Handle window resizing and keep the framebuffer and viewport in sync.
14. Add rasterizer tests for edge coverage, degenerate triangles, clipping, and depth ordering.
15. Split rasterization into tiles and process tiles across worker threads.
16. Add benchmarks to measure rendering performance before optimizing further.

## License

MIT, see [LICENSE](LICENSE).
