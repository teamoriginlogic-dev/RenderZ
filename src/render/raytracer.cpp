#include "render/raytracer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>

namespace sr {
namespace {
struct Ray {
  Vec3 origin;
  Vec3 direction;
};
struct Hit {
  float distance = 1.0e30f;
  float u = 0.0f;
  float v = 0.0f;
  std::size_t triangle = 0;
};
struct Bounds {
  Vec3 low{1.0e30f};
  Vec3 high{-1.0e30f};
};
struct Node {
  Bounds bounds;
  int left = -1;
  int right = -1;
  std::size_t begin = 0;
  std::size_t count = 0;
};

float component(Vec3 value, int axis) {
  return axis == 0 ? value.x : axis == 1 ? value.y : value.z;
}
void extend(Bounds& bounds, Vec3 point) {
  bounds.low = {std::min(bounds.low.x, point.x), std::min(bounds.low.y, point.y),
                std::min(bounds.low.z, point.z)};
  bounds.high = {std::max(bounds.high.x, point.x), std::max(bounds.high.y, point.y),
                 std::max(bounds.high.z, point.z)};
}
Vec3 centroid(const Triangle& triangle) {
  return (triangle.vertices[0].position + triangle.vertices[1].position +
          triangle.vertices[2].position) /
         3.0f;
}

class Bvh {
 public:
  explicit Bvh(const Mesh& mesh) : mesh_(mesh), indices_(mesh.triangles.size()) {
    std::iota(indices_.begin(), indices_.end(), 0);
    if (!indices_.empty())
      build(0, indices_.size());
  }
  bool hit(const Ray& ray, Hit& result, float maximum = 1.0e30f) const {
    if (nodes_.empty())
      return false;
    bool found = false;
    std::array<int, 128> stack{};
    int size = 1;
    stack[0] = 0;
    while (size > 0) {
      const Node& node = nodes_[stack[--size]];
      if (!boxHit(node.bounds, ray, std::min(result.distance, maximum)))
        continue;
      if (node.count > 0) {
        for (std::size_t i = node.begin; i < node.begin + node.count; ++i)
          found = triangleHit(ray, indices_[i], result, maximum) || found;
      } else if (size + 2 <= static_cast<int>(stack.size())) {
        stack[size++] = node.left;
        stack[size++] = node.right;
      }
    }
    return found;
  }

 private:
  int build(std::size_t begin, std::size_t end) {
    const int index = static_cast<int>(nodes_.size());
    nodes_.push_back({});
    Bounds bounds;
    Bounds centers;
    for (std::size_t i = begin; i < end; ++i) {
      const auto& t = mesh_.triangles[indices_[i]];
      for (const auto& v : t.vertices) extend(bounds, v.position);
      extend(centers, centroid(t));
    }
    nodes_[index].bounds = bounds;
    if (end - begin <= 4) {
      nodes_[index].begin = begin;
      nodes_[index].count = end - begin;
      return index;
    }
    const Vec3 extent = centers.high - centers.low;
    int axis = extent.y > extent.x ? 1 : 0;
    if (component(extent, 2) > component(extent, axis))
      axis = 2;
    const auto middle = begin + (end - begin) / 2;
    std::nth_element(indices_.begin() + begin, indices_.begin() + middle, indices_.begin() + end,
                     [&](auto a, auto b) {
                       return component(centroid(mesh_.triangles[a]), axis) <
                              component(centroid(mesh_.triangles[b]), axis);
                     });
    const int left = build(begin, middle), right = build(middle, end);
    nodes_[index].left = left;
    nodes_[index].right = right;
    return index;
  }
  bool boxHit(const Bounds& b, const Ray& r, float maxT) const {
    float lo = 0.001f, hi = maxT;
    for (int a = 0; a < 3; ++a) {
      float o = component(r.origin, a), d = component(r.direction, a);
      if (std::fabs(d) < 1e-8f) {
        if (o < component(b.low, a) || o > component(b.high, a))
          return false;
        continue;
      }
      float x = (component(b.low, a) - o) / d, y = (component(b.high, a) - o) / d;
      if (x > y)
        std::swap(x, y);
      lo = std::max(lo, x);
      hi = std::min(hi, y);
      if (hi < lo)
        return false;
    }
    return true;
  }
  bool triangleHit(const Ray& r, std::size_t index, Hit& hit, float maxT) const {
    const auto& t = mesh_.triangles[index];
    Vec3 a = t.vertices[0].position, b = t.vertices[1].position, c = t.vertices[2].position;
    Vec3 e1 = b - a, e2 = c - a, p = cross(r.direction, e2);
    float det = dot(e1, p);
    if (std::fabs(det) < 1e-8f)
      return false;
    float inv = 1.0f / det;
    Vec3 s = r.origin - a;
    float u = dot(s, p) * inv;
    if (u < 0 || u > 1)
      return false;
    Vec3 q = cross(s, e1);
    float v = dot(r.direction, q) * inv;
    if (v < 0 || u + v > 1)
      return false;
    float d = dot(e2, q) * inv;
    if (d <= 0.001f || d >= std::min(hit.distance, maxT))
      return false;
    hit = {d, u, v, index};
    return true;
  }
  const Mesh& mesh_;
  std::vector<std::size_t> indices_;
  std::vector<Node> nodes_;
};

Color shadeHit(const Ray& ray, const Hit& hit, const Mesh& mesh, const Bvh& bvh,
               const std::vector<const Texture*>& textures) {
  const Triangle& t = mesh.triangles[hit.triangle];
  float w = 1 - hit.u - hit.v;
  Vec3 point = ray.origin + ray.direction * hit.distance;
  Vec3 normal = normalize(t.vertices[0].normal * w + t.vertices[1].normal * hit.u +
                          t.vertices[2].normal * hit.v);
  if (dot(normal, ray.direction) > 0)
    normal = -normal;
  Vec3 color = t.vertices[0].color * w + t.vertices[1].color * hit.u + t.vertices[2].color * hit.v;
  Vec2 uv{t.vertices[0].texCoord.x * w + t.vertices[1].texCoord.x * hit.u +
              t.vertices[2].texCoord.x * hit.v,
          t.vertices[0].texCoord.y * w + t.vertices[1].texCoord.y * hit.u +
              t.vertices[2].texCoord.y * hit.v};
  if (t.materialIndex && *t.materialIndex < mesh.materials.size()) {
    const auto mi = *t.materialIndex;
    const auto& m = mesh.materials[mi];
    color = {color.x * m.diffuseColor.x, color.y * m.diffuseColor.y, color.z * m.diffuseColor.z};
    if (mi < textures.size() && textures[mi]) {
      Color tex = textures[mi]->sampleNearest(uv);
      color = {color.x * ((tex >> 16) & 255) / 255.0f, color.y * ((tex >> 8) & 255) / 255.0f,
               color.z * (tex & 255) / 255.0f};
    }
  }
  Vec3 light = normalize(Vec3(-0.4f, 0.7f, 1.0f));
  Ray shadow{point + normal * 0.002f, light};
  Hit blocker;
  float diffuse = 0.0f;
  if (!bvh.hit(shadow, blocker))
    diffuse = std::max(0.0f, dot(normal, light));
  float intensity = 0.18f + 0.82f * diffuse;
  auto ch = [&](float x) {
    return static_cast<std::uint8_t>(std::clamp(std::lround(x * intensity * 255), 0L, 255L));
  };
  return rgba(ch(color.x), ch(color.y), ch(color.z));
}
}  // namespace

void rayTrace(Framebuffer& fb, const Camera& camera, const Mesh& mesh,
              const std::vector<const Texture*>& textures) {
  Bvh bvh(mesh);
  Vec3 forward = normalize(camera.target() - camera.position()),
       right = normalize(cross(forward, camera.up())), up = normalize(cross(right, forward));
  float half = std::tan(camera.verticalFovRadians() * 0.5f);
  for (int y = 0; y < fb.height(); ++y)
    for (int x = 0; x < fb.width(); ++x) {
      float sx = (2 * (x + 0.5f) / fb.width() - 1) * camera.aspectRatio() * half,
            sy = (1 - 2 * (y + 0.5f) / fb.height()) * half;
      Ray ray{camera.position(), normalize(forward + right * sx + up * sy)};
      Hit hit;
      if (bvh.hit(ray, hit))
        fb.setPixel(x, y, shadeHit(ray, hit, mesh, bvh, textures));
      else
        fb.setPixel(x, y, rgba(18, 22, 32));
    }
}
}  // namespace sr
