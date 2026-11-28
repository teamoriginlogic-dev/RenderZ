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
- 32-bit RGBA framebuffer
- SDL2 window presentation
- Unit tests for the math and framebuffer primitives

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
src/platform/window.*      SDL2 window and texture blit
src/main.cpp               argument parsing and frame loop
tests/renderer_tests.cpp   unit tests
```

## Next steps

- Add a depth buffer and a triangle rasterizer under `src/render/`
- Define a `Mesh` type and a simple scene representation
- Add a `Camera` with view/projection matrices
- Split rasterization across worker threads or tiles

## License

MIT, see [LICENSE](LICENSE).
