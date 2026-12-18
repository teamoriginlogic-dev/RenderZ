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
21. ✓ Add mouse-look camera controls with right-button mouse capture and Shift+scroll zoom.
22. ✓ Reload the current OBJ, MTL, and texture assets when `R` is pressed.
23. Add toggleable wireframe, normal, and depth debug visualizations.
24. Show FPS, frame time, camera, and model information in a debug panel drawn through the overlay from task 33.
25. Add structured logging with debug, info, warning, and error levels.
26. Add a separate log window with a configurable minimum severity level, drawn through the overlay from task 33.
27. Support point and spot lights alongside directional lighting.
28. Add flat and smooth shading modes.
29. Support alpha blending for transparent materials.
30. Add an option to save the current rendered frame as a PNG screenshot, and ignore `*.png` or an output directory in `.gitignore` in the same change.

## Prerequisites

The Simulus tasks below assume these are in place first.

31. Rename the app target and project text from `software-renderer` to `simulus` in one commit: the CMake `project()` and `add_executable()` names, the SDL window title, the usage strings, and the build commands in `README.md`, `CONTRIBUTION.md`, and `AGENTS.md`, keeping the `sr` namespace.
32. Add a shared thread pool in `src/platform/` and move the tile rasterizer onto it, so the simulation and solver work below borrows the same workers instead of spawning its own.
33. Add a text and 2D overlay path in `src/render/` (glyph atlas, lines, rectangles, and a chart primitive) that the debug panel, the log window, the picking and measurement readouts, and the plots all draw through.
34. Add mode dispatch in `src/main.cpp` so `--model` and `--molecule` are exactly one of, replacing the current required `--model` check, and update the usage text and the README options table to match.
35. Fix the simulation units once in the atom types: positions in ångströms, masses in amu, time in femtoseconds, energies in kcal/mol, and say so in the type comments.
36. Add automatic camera framing to a molecule's bounding box with a move speed scaled to its size, instead of the fixed near 0.1 / far 100 planes, the (0, 0, 5) start position, and the 2.5 units per second move speed.
37. Add `src/md/` for `sr::md` and name it alongside `src/core/`, `src/render/`, and `src/platform/` in `AGENTS.md` and `CONTRIBUTION.md`.

## Simulus: bio-chemical simulator

The tasks below convert the renderer into a bio-chemical simulator, renderer, and tool. Chemistry and simulation code lives under `sr::chem` in `src/core/` and `sr::md` in `src/md/`, and drawing code stays in `src/render/`.

38. Add periodic-table element data (symbol, atomic number, atomic mass, covalent and van der Waals radii, CPK color) in `sr::chem` under `src/core/`.
39. Add `Atom`, `Bond`, and `Molecule` types in the units fixed by task 35.
40. Load molecules from XYZ and PDB files (`ATOM`, `HETATM`, `CONECT`), preserving element, serial, residue, chain, and B-factor, and keeping the first alternate location and the first `MODEL` record.
41. Parse the chain and residue hierarchy and the `HELIX` and `SHEET` records into `Molecule`.
42. Add a `--molecule <path>` option to the viewer through the mode dispatch from task 34, reusing the camera controls, the framing from task 36, and `R` reload.
43. Render atoms as depth-correct, lit spheres colored by element in a space-filling style, using sphere impostors in the rasterizer and analytic sphere intersection in the ray tracer.
44. Infer bonds from covalent radii with a spatial grid when a file has no `CONECT` records.
45. Render bonds as cylinders and add switchable space-filling, ball-and-stick, and line styles.
46. Add mouse-ray atom picking that reports the selected atom's element, serial, residue, and position in the overlay from task 33.
47. Add distance, angle, and dihedral measurements between picked atoms, shown in the overlay from task 33.
48. Add color-by modes for element, chain, residue type, and B-factor, reading the hierarchy and B-factor from tasks 40 and 41.
49. Render protein backbones as smooth spline tubes through the C-alpha trace.
50. Render helices and sheets as cartoon ribbons with arrowheads on strands, using the `HELIX` and `SHEET` records from task 41.
51. Compute per-atom solvent-accessible surface area (Shrake-Rupley) and add a color-by mode for it.
52. Detect hydrogen bonds and close contacts between atoms or residues and draw them as dashed lines through the overlay from task 33.
53. Add an `sr::md` system type in `src/md/` (positions, velocities, forces, masses) and a velocity Verlet integrator with a fixed timestep.
54. Add atom typing and a small force-field parameter table for bonds, angles, torsions, Lennard-Jones terms, and partial charges.
55. Add bonded forces: harmonic bond stretch, angle bend, and periodic torsion, checked against numerical gradients.
56. Add a periodic simulation box with the minimum-image convention and render its outline.
57. Add Lennard-Jones and Coulomb forces with a cutoff and a cell-list neighbor search built on the periodic box from task 56, parallelized across the thread pool from task 32.
58. Add steepest-descent energy minimization.
59. Add a thermostat with reported kinetic, potential, and total energy and temperature, and test energy conservation without it.
60. Run the simulation live alongside rendering with pause, single-step, and speed controls, where rendering reads a position snapshot the simulation publishes each frame rather than the live arrays, and `R` reloads the molecule and resets the simulation instead of only reloading assets.
61. Record trajectories, save them as multi-frame XYZ, and play them back with frame scrubbing.
62. Add well-mixed reaction kinetics with species, mass-action reactions, a plain-text network file format, and an RK4 solver.
63. Add a Gillespie stochastic simulation algorithm for the same reaction networks.
64. Plot species amounts over time in an on-screen chart with axes and a legend, drawn through the overlay from task 33.
65. Add enzyme kinetics models (Michaelis-Menten and competitive inhibition) with example network files.
66. Add a 2D reaction-diffusion grid solver (Gray-Scott) tiled across the thread pool from task 32 and render concentrations as a color-mapped heatmap with a legend through the overlay from task 33.
67. Import a minimal SBML subset (species, parameters, reactions, and kinetic laws) as reaction networks.
68. Export the current molecule to PDB or XYZ and species time series to CSV.
