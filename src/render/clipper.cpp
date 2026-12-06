#include "render/clipper.h"

#include <cmath>
#include <vector>

namespace sr {
namespace {

using Polygon = std::vector<ClipVertex>;

enum class ClipPlane { left, right, bottom, top, near, far };

float distanceToPlane(Vec4 point, ClipPlane plane) noexcept {
  switch (plane) {
    case ClipPlane::left:
      return point.x + point.w;
    case ClipPlane::right:
      return point.w - point.x;
    case ClipPlane::bottom:
      return point.y + point.w;
    case ClipPlane::top:
      return point.w - point.y;
    case ClipPlane::near:
      return point.z + point.w;
    case ClipPlane::far:
      return point.w - point.z;
  }
  return -1.0f;
}

bool isFinite(Vec4 point) noexcept {
  return std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z) &&
         std::isfinite(point.w);
}

Vec4 interpolate(Vec4 a, Vec4 b, float t) noexcept {
  if (t <= 0.0f) {
    return a;
  }
  if (t >= 1.0f) {
    return b;
  }
  return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t,
          a.w + (b.w - a.w) * t};
}

bool samePoint(Vec4 a, Vec4 b) noexcept {
  return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}

bool isFinite(ClipVertex vertex) noexcept {
  return isFinite(vertex.position) && isFinite(vertex.attributes) &&
         std::isfinite(vertex.normal.x) && std::isfinite(vertex.normal.y) &&
         std::isfinite(vertex.normal.z) && std::isfinite(vertex.texCoord.x) &&
         std::isfinite(vertex.texCoord.y);
}

Vec3 interpolate(Vec3 a, Vec3 b, float t) noexcept {
  if (t <= 0.0f) {
    return a;
  }
  if (t >= 1.0f) {
    return b;
  }
  return lerp(a, b, t);
}

Vec2 interpolate(Vec2 a, Vec2 b, float t) noexcept {
  if (t <= 0.0f) {
    return a;
  }
  if (t >= 1.0f) {
    return b;
  }
  return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

ClipVertex interpolate(ClipVertex a, ClipVertex b, float t) noexcept {
  return {interpolate(a.position, b.position, t), interpolate(a.attributes, b.attributes, t),
          interpolate(a.normal, b.normal, t), interpolate(a.texCoord, b.texCoord, t)};
}

bool samePoint(ClipVertex a, ClipVertex b) noexcept {
  return samePoint(a.position, b.position) && samePoint(a.attributes, b.attributes) &&
         a.normal.x == b.normal.x && a.normal.y == b.normal.y && a.normal.z == b.normal.z &&
         a.texCoord.x == b.texCoord.x && a.texCoord.y == b.texCoord.y;
}

void appendDistinct(Polygon& polygon, ClipVertex point) {
  if (polygon.empty() || !samePoint(polygon.back(), point)) {
    polygon.push_back(point);
  }
}

Polygon clipAgainstPlane(const Polygon& polygon, ClipPlane plane) {
  Polygon clipped;
  if (polygon.empty()) {
    return clipped;
  }

  ClipVertex previous = polygon.back();
  float previousDistance = distanceToPlane(previous.position, plane);
  bool previousInside = previousDistance >= 0.0f;
  for (const ClipVertex current : polygon) {
    const float currentDistance = distanceToPlane(current.position, plane);
    const bool currentInside = currentDistance >= 0.0f;
    if (currentInside != previousInside) {
      const float t = previousDistance / (previousDistance - currentDistance);
      appendDistinct(clipped, interpolate(previous, current, t));
    }
    if (currentInside) {
      appendDistinct(clipped, current);
    }

    previous = current;
    previousDistance = currentDistance;
    previousInside = currentInside;
  }
  if (clipped.size() > 1 && samePoint(clipped.front(), clipped.back())) {
    clipped.pop_back();
  }
  return clipped;
}

}  // namespace

std::vector<ClipAttributeTriangle> clipTriangle(const ClipAttributeTriangle& triangle) {
  for (const ClipVertex vertex : triangle) {
    if (!isFinite(vertex)) {
      return {};
    }
  }

  Polygon polygon(triangle.begin(), triangle.end());
  constexpr ClipPlane planes[] = {ClipPlane::left, ClipPlane::right, ClipPlane::bottom,
                                  ClipPlane::top,  ClipPlane::near,  ClipPlane::far};
  for (const ClipPlane plane : planes) {
    polygon = clipAgainstPlane(polygon, plane);
    if (polygon.size() < 3) {
      return {};
    }
  }

  std::vector<ClipAttributeTriangle> result;
  result.reserve(polygon.size() - 2);
  for (std::size_t i = 1; i + 1 < polygon.size(); ++i) {
    result.push_back({polygon[0], polygon[i], polygon[i + 1]});
  }
  return result;
}

std::vector<ClipTriangle> clipTriangle(const ClipTriangle& triangle) {
  ClipAttributeTriangle attributed;
  for (std::size_t i = 0; i < triangle.size(); ++i) {
    attributed[i].position = triangle[i];
  }

  const auto clipped = clipTriangle(attributed);
  std::vector<ClipTriangle> result;
  result.reserve(clipped.size());
  for (const ClipAttributeTriangle& output : clipped) {
    result.push_back({output[0].position, output[1].position, output[2].position});
  }
  return result;
}

}  // namespace sr
