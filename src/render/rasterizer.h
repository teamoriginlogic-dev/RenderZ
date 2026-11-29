#pragma once

#include "core/math.h"
#include "render/framebuffer.h"

namespace sr {

// Rasterizes a triangle whose vertices are in framebuffer pixel coordinates, with the origin at
// the upper left and +Y pointing down. Pixel centers are sampled and shared edges use a top-left
// fill rule.
void rasterizeTriangle(Framebuffer& framebuffer, Vec2 a, Vec2 b, Vec2 c, Color color) noexcept;

}  // namespace sr
