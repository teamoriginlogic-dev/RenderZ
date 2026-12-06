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
- Framebuffer-space triangle rasterization with consistent shared-edge coverage
- 32-bit RGBA framebuffer
- SDL2 window presentation
- Unit tests for math, geometry, framebuffer, and triangle rasterization

The app still draws a placeholder gradient in `renderFrame()`; triangle
rasterization is available as a framebuffer-space helper but is not yet wired
into the frame loop.

## Requirements

- CMake 3.21 or newer
- A C++20 compiler
- SDL2

## Contribution

From the repository root, configure, build, test, and launch the app with:

```sh
cmake --preset default
cmake --build --preset default --parallel 2
ctest --preset default
./build/software-renderer
./build/software-renderer --help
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
src/render/rasterizer.*    framebuffer-space triangle rasterization
src/platform/window.*      SDL2 window and texture blit
src/main.cpp               argument parsing and frame loop
tests/renderer_tests.cpp   unit tests
ROADMAP.md                 planned tasks and progress
```

## Next steps

The planned tasks are listed in [ROADMAP.md](ROADMAP.md). A `✓` after a task's number means it is done.

## License

MIT, see [LICENSE](LICENSE).
