#include "render/clipper.h"

#include <cmath>
#include <vector>

namespace sr {
namespace {

using Polygon = std::vector<Vec4>;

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

void appendDistinct(Polygon& polygon, Vec4 point) {
  if (polygon.empty() || !samePoint(polygon.back(), point)) {
    polygon.push_back(point);
  }
}

Polygon clipAgainstPlane(const Polygon& polygon, ClipPlane plane) {
  Polygon clipped;
  if (polygon.empty()) {
    return clipped;
  }

  Vec4 previous = polygon.back();
  float previousDistance = distanceToPlane(previous, plane);
  bool previousInside = previousDistance >= 0.0f;
  for (const Vec4 current : polygon) {
    const float currentDistance = distanceToPlane(current, plane);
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

std::vector<ClipTriangle> clipTriangle(const ClipTriangle& triangle) {
  for (const Vec4 vertex : triangle) {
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

  std::vector<ClipTriangle> result;
  result.reserve(polygon.size() - 2);
  for (std::size_t i = 1; i + 1 < polygon.size(); ++i) {
    result.push_back({polygon[0], polygon[i], polygon[i + 1]});
  }
  return result;
}

}  // namespace sr
