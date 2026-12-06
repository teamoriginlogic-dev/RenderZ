#include "render/rasterizer.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "render/texture.h"

namespace sr {
namespace {

double edge(Vec2 a, Vec2 b, double x, double y) noexcept {
  return (static_cast<double>(b.x) - a.x) * (y - a.y) -
         (static_cast<double>(b.y) - a.y) * (x - a.x);
}

bool isTopLeftEdge(Vec2 a, Vec2 b) noexcept {
  const double dx = static_cast<double>(b.x) - a.x;
  const double dy = static_cast<double>(b.y) - a.y;
  return dy < 0.0 || (dy == 0.0 && dx > 0.0);
}

bool isInsideEdge(double value, bool topLeft) noexcept {
  return value > 0.0 || (value == 0.0 && topLeft);
}

bool isFinite(Vec2 point) noexcept {
  return std::isfinite(point.x) && std::isfinite(point.y);
}

bool isFinite(Vec4 value) noexcept {
  return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z) &&
         std::isfinite(value.w);
}

bool isFinite(Vec3 value) noexcept {
  return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

Color colorFromAttributes(Vec4 attributes, float intensity) noexcept {
  const auto channel = [](float value) {
    const float clamped = std::clamp(value, 0.0f, 1.0f);
    return static_cast<std::uint8_t>(clamped * 255.0f + 0.5f);
  };
  return rgba(channel(attributes.x * intensity), channel(attributes.y * intensity),
              channel(attributes.z * intensity), channel(attributes.w));
}

Color vertexColorShader(const RasterFragment& fragment, void*) noexcept {
  return colorFromAttributes(fragment.attributes, 1.0f);
}

struct LightingContext {
  Vec3 directionToLight;
  float ambientIntensity;
};

Color directionalLightShader(const RasterFragment& fragment, void* userData) noexcept {
  const auto& lighting = *static_cast<const LightingContext*>(userData);
  const Vec3 normal = normalize(fragment.normal);
  const float diffuse = std::max(0.0f, dot(normal, lighting.directionToLight));
  const float intensity = lighting.ambientIntensity + (1.0f - lighting.ambientIntensity) * diffuse;
  return colorFromAttributes(fragment.attributes, intensity);
}

Color textureShader(const RasterFragment& fragment, void* userData) noexcept {
  const auto* texture = static_cast<const Texture* const*>(userData);
  return (*texture)->sampleNearest(fragment.texCoord);
}

void rasterizeTriangleImpl(Framebuffer& framebuffer, Vec2 a, Vec2 b, Vec2 c, float depth,
                           Color color, bool useDepth, std::array<RasterVertex, 3>* interpolants,
                           FragmentShader shader, void* userData, bool cullBackFaces) noexcept {
  if (!isFinite(a) || !isFinite(b) || !isFinite(c) || (useDepth && !std::isfinite(depth))) {
    return;
  }
  if (interpolants != nullptr) {
    if (shader == nullptr) {
      return;
    }
    for (const RasterVertex& vertex : *interpolants) {
      if (!isFinite(vertex.position) || !std::isfinite(vertex.depth) ||
          !std::isfinite(vertex.reciprocalW) || vertex.reciprocalW <= 0.0f ||
          !isFinite(vertex.attributes) || !isFinite(vertex.normal) || !isFinite(vertex.texCoord)) {
        return;
      }
    }
  }

  double area = edge(a, b, c.x, c.y);
  if (area == 0.0) {
    return;
  }
  // Framebuffer Y grows downward, so CCW front faces have negative signed area.
  if (cullBackFaces && area > 0.0) {
    return;
  }
  if (area < 0.0) {
    std::swap(b, c);
    if (interpolants != nullptr) {
      std::swap((*interpolants)[1], (*interpolants)[2]);
    }
    area = -area;
  }

  const double minX =
      std::min({static_cast<double>(a.x), static_cast<double>(b.x), static_cast<double>(c.x)});
  const double maxX =
      std::max({static_cast<double>(a.x), static_cast<double>(b.x), static_cast<double>(c.x)});
  const double minY =
      std::min({static_cast<double>(a.y), static_cast<double>(b.y), static_cast<double>(c.y)});
  const double maxY =
      std::max({static_cast<double>(a.y), static_cast<double>(b.y), static_cast<double>(c.y)});

  const double lastPixelX = static_cast<double>(framebuffer.width() - 1);
  const double lastPixelY = static_cast<double>(framebuffer.height() - 1);
  if (maxX < 0.5 || minX > lastPixelX + 0.5 || maxY < 0.5 || minY > lastPixelY + 0.5) {
    return;
  }

  const int firstX = static_cast<int>(std::max(0.0, std::ceil(minX - 0.5)));
  const int finalX = static_cast<int>(std::min(lastPixelX, std::floor(maxX - 0.5)));
  const int firstY = static_cast<int>(std::max(0.0, std::ceil(minY - 0.5)));
  const int finalY = static_cast<int>(std::min(lastPixelY, std::floor(maxY - 0.5)));
  if (firstX > finalX || firstY > finalY) {
    return;
  }

  const bool edgeABTopLeft = isTopLeftEdge(a, b);
  const bool edgeBCTopLeft = isTopLeftEdge(b, c);
  const bool edgeCATopLeft = isTopLeftEdge(c, a);

  for (int y = firstY; y <= finalY; ++y) {
    const double sampleY = static_cast<double>(y) + 0.5;
    for (int x = firstX; x <= finalX; ++x) {
      const double sampleX = static_cast<double>(x) + 0.5;
      if (isInsideEdge(edge(a, b, sampleX, sampleY), edgeABTopLeft) &&
          isInsideEdge(edge(b, c, sampleX, sampleY), edgeBCTopLeft) &&
          isInsideEdge(edge(c, a, sampleX, sampleY), edgeCATopLeft)) {
        if (interpolants != nullptr) {
          const auto& vertices = *interpolants;
          const double weightA = edge(b, c, sampleX, sampleY) / area;
          const double weightB = edge(c, a, sampleX, sampleY) / area;
          const double weightC = edge(a, b, sampleX, sampleY) / area;
          const float fragmentDepth =
              static_cast<float>(weightA * vertices[0].depth + weightB * vertices[1].depth +
                                 weightC * vertices[2].depth);
          const double reciprocalW = weightA * vertices[0].reciprocalW +
                                     weightB * vertices[1].reciprocalW +
                                     weightC * vertices[2].reciprocalW;
          const Vec4 attributes{
              static_cast<float>((weightA * vertices[0].attributes.x * vertices[0].reciprocalW +
                                  weightB * vertices[1].attributes.x * vertices[1].reciprocalW +
                                  weightC * vertices[2].attributes.x * vertices[2].reciprocalW) /
                                 reciprocalW),
              static_cast<float>((weightA * vertices[0].attributes.y * vertices[0].reciprocalW +
                                  weightB * vertices[1].attributes.y * vertices[1].reciprocalW +
                                  weightC * vertices[2].attributes.y * vertices[2].reciprocalW) /
                                 reciprocalW),
              static_cast<float>((weightA * vertices[0].attributes.z * vertices[0].reciprocalW +
                                  weightB * vertices[1].attributes.z * vertices[1].reciprocalW +
                                  weightC * vertices[2].attributes.z * vertices[2].reciprocalW) /
                                 reciprocalW),
              static_cast<float>((weightA * vertices[0].attributes.w * vertices[0].reciprocalW +
                                  weightB * vertices[1].attributes.w * vertices[1].reciprocalW +
                                  weightC * vertices[2].attributes.w * vertices[2].reciprocalW) /
                                 reciprocalW)};
          const Vec3 normal{
              static_cast<float>((weightA * vertices[0].normal.x * vertices[0].reciprocalW +
                                  weightB * vertices[1].normal.x * vertices[1].reciprocalW +
                                  weightC * vertices[2].normal.x * vertices[2].reciprocalW) /
                                 reciprocalW),
              static_cast<float>((weightA * vertices[0].normal.y * vertices[0].reciprocalW +
                                  weightB * vertices[1].normal.y * vertices[1].reciprocalW +
                                  weightC * vertices[2].normal.y * vertices[2].reciprocalW) /
                                 reciprocalW),
              static_cast<float>((weightA * vertices[0].normal.z * vertices[0].reciprocalW +
                                  weightB * vertices[1].normal.z * vertices[1].reciprocalW +
                                  weightC * vertices[2].normal.z * vertices[2].reciprocalW) /
                                 reciprocalW)};
          const Vec2 texCoord{
              static_cast<float>((weightA * vertices[0].texCoord.x * vertices[0].reciprocalW +
                                  weightB * vertices[1].texCoord.x * vertices[1].reciprocalW +
                                  weightC * vertices[2].texCoord.x * vertices[2].reciprocalW) /
                                 reciprocalW),
              static_cast<float>((weightA * vertices[0].texCoord.y * vertices[0].reciprocalW +
                                  weightB * vertices[1].texCoord.y * vertices[1].reciprocalW +
                                  weightC * vertices[2].texCoord.y * vertices[2].reciprocalW) /
                                 reciprocalW)};
          const RasterFragment fragment{x, y, fragmentDepth, attributes, normal, texCoord};
          framebuffer.setPixelDepth(x, y, fragmentDepth, shader(fragment, userData));
        } else if (useDepth) {
          framebuffer.setPixelDepth(x, y, depth, color);
        } else {
          framebuffer.setPixel(x, y, color);
        }
      }
    }
  }
}

}  // namespace

void rasterizeTriangle(Framebuffer& framebuffer, Vec2 a, Vec2 b, Vec2 c, Color color,
                       bool cullBackFaces) noexcept {
  rasterizeTriangleImpl(framebuffer, a, b, c, 0.0f, color, false, nullptr, nullptr, nullptr,
                        cullBackFaces);
}

void rasterizeTriangle(Framebuffer& framebuffer, Vec2 a, Vec2 b, Vec2 c, float depth, Color color,
                       bool cullBackFaces) noexcept {
  rasterizeTriangleImpl(framebuffer, a, b, c, depth, color, true, nullptr, nullptr, nullptr,
                        cullBackFaces);
}

void rasterizeTriangle(Framebuffer& framebuffer, const std::array<RasterVertex, 3>& triangle,
                       FragmentShader shader, void* userData, bool cullBackFaces) noexcept {
  std::array<RasterVertex, 3> reordered = triangle;
  rasterizeTriangleImpl(framebuffer, reordered[0].position, reordered[1].position,
                        reordered[2].position, 0.0f, 0, true, &reordered, shader, userData,
                        cullBackFaces);
}

void rasterizeColoredTriangle(Framebuffer& framebuffer, const std::array<RasterVertex, 3>& triangle,
                              bool cullBackFaces) noexcept {
  rasterizeTriangle(framebuffer, triangle, vertexColorShader, nullptr, cullBackFaces);
}

void rasterizeLitTriangle(Framebuffer& framebuffer, const std::array<RasterVertex, 3>& triangle,
                          Vec3 directionToLight, float ambientIntensity,
                          bool cullBackFaces) noexcept {
  LightingContext lighting{normalize(directionToLight), std::clamp(ambientIntensity, 0.0f, 1.0f)};
  rasterizeTriangle(framebuffer, triangle, directionalLightShader, &lighting, cullBackFaces);
}

void rasterizeTexturedTriangle(Framebuffer& framebuffer,
                               const std::array<RasterVertex, 3>& triangle, const Texture& texture,
                               bool cullBackFaces) noexcept {
  const Texture* texturePointer = &texture;
  rasterizeTriangle(framebuffer, triangle, textureShader, &texturePointer, cullBackFaces);
}

}  // namespace sr
