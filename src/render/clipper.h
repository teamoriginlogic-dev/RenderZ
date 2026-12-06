#pragma once

#include <array>
#include <vector>

#include "core/math.h"

namespace sr {

using ClipTriangle = std::array<Vec4, 3>;

struct ClipVertex {
  Vec4 position;
  Vec4 attributes{};
  Vec3 normal{0.0f, 0.0f, 1.0f};
  Vec2 texCoord{};
};

using ClipAttributeTriangle = std::array<ClipVertex, 3>;

// Clips a homogeneous clip-space triangle against -w <= x,y,z <= w and
// triangulates the visible polygon as a fan. Non-finite input is discarded.
std::vector<ClipTriangle> clipTriangle(const ClipTriangle& triangle);

// Preserves vertex attributes by interpolating them at generated clip intersections.
std::vector<ClipAttributeTriangle> clipTriangle(const ClipAttributeTriangle& triangle);

}  // namespace sr
