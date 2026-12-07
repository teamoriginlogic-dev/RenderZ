# Roadmap

This file lists every planned task for the renderer, in order. A `✓` right after a number means the task is done.

1. ✓ Add vertex and triangle geometry types with right-handed, counter-clockwise front-face conventions (`src/render/geometry.h`).
2. ✓ Add a triangle rasterizer under `src/render/` with consistent edge coverage.
3. ✓ Add a depth buffer and depth testing so nearer triangles hide farther ones.
4. ✓ Add model, view, and projection transforms with a `Camera` type.
5. ✓ Clip triangles against the camera view before rasterizing them.
6. ✓ Interpolate depth and vertex attributes correctly across rasterized triangles.
7. ✓ Add back-face culling to skip triangles facing away from the camera.
8. ✓ Add per-vertex colors and interpolate them across triangle surfaces.
9. ✓ Add surface normals and basic directional lighting.
10. ✓ Add texture coordinates and a simple texture sampler.
11. ✓ Load a basic mesh format such as Wavefront OBJ.
12. ✓ Add keyboard controls to move the camera through a scene.
13. ✓ Handle window resizing and keep the framebuffer and viewport in sync.
14. ✓ Add rasterizer tests for edge coverage, degenerate triangles, clipping, and depth ordering.
15. ✓ Split rasterization into tiles and process tiles across worker threads.
16. ✓ Add benchmarks to measure rendering performance before optimizing further.
17. ✓ Add an OBJ viewer that requires `--model <path>` and renders the mesh in its authored coordinates with the existing camera controls.
18. ✓ Load OBJ vertex colors and MTL diffuse colors (`Kd`), preserving material assignments on triangles.
19. ✓ Load PNG and JPEG textures through SDL_image and apply MTL diffuse maps (`map_Kd`) using OBJ texture coordinates.
20. ✓ Add selectable CPU ray tracing for loaded meshes with BVH triangle intersection, diffuse shading, and hard shadows; reuse loaded colors, materials, and textures.
