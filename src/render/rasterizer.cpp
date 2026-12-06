#include "render/rasterizer.h"

#include <algorithm>
#include <cmath>
#include <utility>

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

void rasterizeTriangleImpl(Framebuffer& framebuffer, Vec2 a, Vec2 b, Vec2 c, float depth,
                           Color color, bool useDepth) noexcept {
  if (!isFinite(a) || !isFinite(b) || !isFinite(c) || (useDepth && !std::isfinite(depth))) {
    return;
  }

  double area = edge(a, b, c.x, c.y);
  if (area == 0.0) {
    return;
  }
  if (area < 0.0) {
    std::swap(b, c);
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
        if (useDepth) {
          framebuffer.setPixelDepth(x, y, depth, color);
        } else {
          framebuffer.setPixel(x, y, color);
        }
      }
    }
  }
}

}  // namespace

void rasterizeTriangle(Framebuffer& framebuffer, Vec2 a, Vec2 b, Vec2 c, Color color) noexcept {
  rasterizeTriangleImpl(framebuffer, a, b, c, 0.0f, color, false);
}

void rasterizeTriangle(Framebuffer& framebuffer, Vec2 a, Vec2 b, Vec2 c, float depth,
                       Color color) noexcept {
  rasterizeTriangleImpl(framebuffer, a, b, c, depth, color, true);
}

}  // namespace sr
