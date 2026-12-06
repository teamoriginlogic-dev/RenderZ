#pragma once

#include <array>
#include <vector>

#include "core/math.h"

namespace sr {

using ClipTriangle = std::array<Vec4, 3>;

// Clips a homogeneous clip-space triangle against -w <= x,y,z <= w and
// triangulates the visible polygon as a fan. Non-finite input is discarded.
std::vector<ClipTriangle> clipTriangle(const ClipTriangle& triangle);

}  // namespace sr
