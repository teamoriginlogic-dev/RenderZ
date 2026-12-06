#pragma once

#include <array>
#include <vector>

#include "core/math.h"
#include "render/framebuffer.h"

namespace sr {

class Texture;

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
  // View-space normal used for lighting.
  Vec3 normal{0.0f, 0.0f, 1.0f};
  Vec2 texCoord{};
};

struct RasterFragment {
  int x;
  int y;
  float depth;
  Vec4 attributes;
  Vec3 normal;
  Vec2 texCoord;
};

using FragmentShader = Color (*)(const RasterFragment& fragment, void* userData) noexcept;

struct RasterCommand {
  std::array<RasterVertex, 3> triangle;
  FragmentShader shader = nullptr;
  void* userData = nullptr;
  bool cullBackFaces = false;
};

struct DirectionalLight {
  Vec3 directionToLight{0.0f, 0.0f, 1.0f};
  float ambientIntensity = 0.15f;
};

// Public fragment shader for tiled commands. Pass a normalized DirectionalLight as userData;
// ambientIntensity should be in [0, 1].
Color shadeDirectionalLight(const RasterFragment& fragment, void* userData) noexcept;

// Depth is interpolated linearly in screen space. Attributes are perspective-corrected
// using reciprocalW, which should be 1/clip.w for each vertex.
void rasterizeTriangle(Framebuffer& framebuffer, const std::array<RasterVertex, 3>& triangle,
                       FragmentShader shader, void* userData = nullptr,
                       bool cullBackFaces = false) noexcept;

// Uses perspective-correctly interpolated attributes as linear RGBA in [0, 1].
void rasterizeColoredTriangle(Framebuffer& framebuffer, const std::array<RasterVertex, 3>& triangle,
                              bool cullBackFaces = false) noexcept;

// Applies Lambert diffuse lighting. directionToLight and vertex normals are in view space.
void rasterizeLitTriangle(Framebuffer& framebuffer, const std::array<RasterVertex, 3>& triangle,
                          Vec3 directionToLight, float ambientIntensity = 0.15f,
                          bool cullBackFaces = false) noexcept;

void rasterizeTexturedTriangle(Framebuffer& framebuffer,
                               const std::array<RasterVertex, 3>& triangle, const Texture& texture,
                               bool cullBackFaces = false) noexcept;

// Tiles are exclusive pixel regions, so each pixel has one writer. Commands execute in order
// within each tile. Custom fragment shaders must be safe to call concurrently.
void rasterizeTrianglesTiled(Framebuffer& framebuffer, const std::vector<RasterCommand>& commands,
                             int tileSize = 32, unsigned int workerCount = 0);

}  // namespace sr
