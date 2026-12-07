#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "core/math.h"

namespace sr {

// Geometry uses a right-handed coordinate system: +X points right, +Y points
// up, and +Z points toward a viewer looking down the -Z axis. Positions start
// in model space and will be transformed into view and clip space by later
// pipeline stages. Framebuffer pixel coordinates are separate: their origin is
// at the upper left and their +Y direction points down.
struct Vertex {
  Vec3 position{};
  // Linear RGB, defaulting to white so existing position-only vertices remain visible.
  Vec3 color{1.0f, 1.0f, 1.0f};
  // Model-space surface normal; transform it to view space before rasterization.
  Vec3 normal{0.0f, 0.0f, 1.0f};
  // Texture coordinates use normalized UVs with a top-left origin.
  Vec2 texCoord{};
};

// The vertices are stored in their winding order. A front-facing triangle is
// counter-clockwise when viewed from its front. By the right-hand rule,
// cross(v1 - v0, v2 - v0) points out of that front face.
struct Triangle {
  std::array<Vertex, 3> vertices{};
  // Index into the owning mesh's material table when loaded from a material-aware format.
  std::optional<std::size_t> materialIndex;
};

}  // namespace sr
