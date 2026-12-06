#pragma once

#include <array>

#include "core/math.h"
#include "render/framebuffer.h"

namespace sr {

// Rasterizes a triangle whose vertices are in framebuffer pixel coordinates, with the origin at
// the upper left and +Y pointing down. Pixel centers are sampled and shared edges use a top-left
// fill rule.
void rasterizeTriangle(Framebuffer& framebuffer, Vec2 a, Vec2 b, Vec2 c, Color color,
                       bool cullBackFaces = false) noexcept;

// Rasterizes with one depth value for the entire triangle. Smaller finite values are nearer.
void rasterizeTriangle(Framebuffer& framebuffer, Vec2 a, Vec2 b, Vec2 c, float depth, Color color,
                       bool cullBackFaces = false) noexcept;

struct RasterVertex {
  Vec2 position;
  float depth = 0.0f;
  float reciprocalW = 1.0f;
  Vec4 attributes{};
};

struct RasterFragment {
  int x;
  int y;
  float depth;
  Vec4 attributes;
};

using FragmentShader = Color (*)(const RasterFragment& fragment, void* userData) noexcept;

// Depth is interpolated linearly in screen space. Attributes are perspective-corrected
// using reciprocalW, which should be 1/clip.w for each vertex.
void rasterizeTriangle(Framebuffer& framebuffer, const std::array<RasterVertex, 3>& triangle,
                       FragmentShader shader, void* userData = nullptr,
                       bool cullBackFaces = false) noexcept;

// Uses perspective-correctly interpolated attributes as linear RGBA in [0, 1].
void rasterizeColoredTriangle(Framebuffer& framebuffer, const std::array<RasterVertex, 3>& triangle,
                              bool cullBackFaces = false) noexcept;

}  // namespace sr
