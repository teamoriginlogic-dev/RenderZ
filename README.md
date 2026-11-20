# software-renderer

A C++20 project template for a graphics renderer that runs on the CPU.

It provides the scaffolding around the renderer itself:

- CMake build with warnings enabled
- Vector and matrix math primitives (`Vec2`, `Vec3`, `Vec4`, `Mat4`)
- 32-bit RGBA framebuffer with PPM export
- SDL2 window presentation, with an automatic headless fallback
- Unit tests and a headless render smoke test

The renderer is intentionally not implemented yet. `renderFrame()` in
`src/main.cpp` draws a placeholder gradient so the frame loop and output
pipeline are visible end to end.

## Requirements

- CMake 3.20 or newer
- A C++20 compiler
- SDL2 (optional; without it the project builds a headless-only binary)

## Build and run

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/software-renderer
```

Render a single frame without opening a window:

```sh
./build/software-renderer --headless --output frame.ppm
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
| `--headless` | Render without a window and write a PPM image |
| `--output <path>` | PPM path used by `--headless` (default `frame.ppm`) |
| `--help` | Show usage |

If SDL2 is unavailable at configure time, or no display is present, the binary
logs a message and falls back to headless rendering. You can also opt out
explicitly with `-DSR_WITH_SDL2=OFF`.

## Layout

```
src/core/math.h            vector and matrix types
src/render/framebuffer.*   color buffer and PPM export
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
