# software-renderer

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

- CMake 3.20 or newer
- A C++20 compiler
- SDL2

## Build and run

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/software-renderer
```

Run the tests:

```sh
ctest --test-dir build --output-on-failure
```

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
