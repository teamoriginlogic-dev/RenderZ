#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "core/math.h"
#include "render/camera.h"
#include "render/clipper.h"
#include "render/framebuffer.h"
#include "render/geometry.h"
#include "render/mesh.h"
#include "render/rasterizer.h"
#include "render/texture.h"

namespace {

int failures = 0;

void check(bool condition, const char* expression, const char* file, int line) {
  if (!condition) {
    std::fprintf(stderr, "%s:%d: check failed: %s\n", file, line, expression);
    ++failures;
  }
}

bool nearlyEqual(float a, float b, float epsilon = 1e-5f) {
  return std::fabs(a - b) <= epsilon;
}

bool nearlyEqual(sr::Vec3 a, sr::Vec3 b, float epsilon = 1e-5f) {
  return nearlyEqual(a.x, b.x, epsilon) && nearlyEqual(a.y, b.y, epsilon) &&
         nearlyEqual(a.z, b.z, epsilon);
}

struct FragmentCapture {
  int count = 0;
  bool capturedFirst = false;
  sr::RasterFragment first{};
};

sr::Color captureFragment(const sr::RasterFragment& fragment, void* userData) noexcept {
  auto& capture = *static_cast<FragmentCapture*>(userData);
  if (!capture.capturedFirst) {
    capture.first = fragment;
    capture.capturedFirst = true;
  }
  ++capture.count;
  return sr::rgba(255, 255, 255);
}

sr::Color constantFragmentColor(const sr::RasterFragment&, void* userData) noexcept {
  return *static_cast<const sr::Color*>(userData);
}

void testVectorMath() {
  using sr::Vec3;

  const Vec3 a(1.0f, 2.0f, 3.0f);
  const Vec3 b(4.0f, 5.0f, 6.0f);

  check(nearlyEqual(sr::dot(a, b), 32.0f), "dot(a, b) == 32", __FILE__, __LINE__);
  check(nearlyEqual(sr::cross(Vec3(1.0f, 0.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f)),
                     Vec3(0.0f, 0.0f, 1.0f)),
        "x cross y == z", __FILE__, __LINE__);
  check(nearlyEqual(sr::length(sr::normalize(a)), 1.0f), "normalize yields unit length",
        __FILE__, __LINE__);
  check(nearlyEqual(sr::lerp(a, b, 0.5f), Vec3(2.5f, 3.5f, 4.5f)), "lerp midpoint",
        __FILE__, __LINE__);
}

void testMatrixMath() {
  using sr::Mat4;
  using sr::Vec3;
  using sr::Vec4;

  const Vec4 point(1.0f, 2.0f, 3.0f, 1.0f);
  const Vec4 translated = sr::translation(Vec3(10.0f, 20.0f, 30.0f)) * point;
  check(nearlyEqual(translated.xyz(), Vec3(11.0f, 22.0f, 33.0f)), "translation",
        __FILE__, __LINE__);

  const Vec4 scaled = sr::scaling(Vec3(2.0f, 2.0f, 2.0f)) * point;
  check(nearlyEqual(scaled.xyz(), Vec3(2.0f, 4.0f, 6.0f)), "scaling", __FILE__, __LINE__);

  const Mat4 identity = Mat4::identity();
  check(nearlyEqual((identity * identity).m[0][0], 1.0f), "identity * identity",
        __FILE__, __LINE__);

  // A point on the camera axis must project to the center of the screen.
  const Mat4 view = sr::lookAt(Vec3(0.0f, 0.0f, 5.0f), Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f));
  const Mat4 projection = sr::perspective(sr::radians(60.0f), 16.0f / 9.0f, 0.1f, 100.0f);
  const Vec4 clip = projection * (view * Vec4(0.0f, 0.0f, 0.0f, 1.0f));
  check(nearlyEqual(clip.x / clip.w, 0.0f) && nearlyEqual(clip.y / clip.w, 0.0f),
        "point on axis projects to screen center", __FILE__, __LINE__);

  const Mat4 model = sr::modelMatrix(Vec3(10.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, sr::radians(90.0f)),
                                     Vec3(2.0f, 2.0f, 2.0f));
  const Vec4 transformed = model * Vec4(1.0f, 0.0f, 0.0f, 1.0f);
  check(nearlyEqual(transformed.xyz(), Vec3(10.0f, 2.0f, 0.0f)),
        "model matrix applies scale, rotation, then translation", __FILE__, __LINE__);

  const sr::Camera camera(Vec3(0.0f, 0.0f, 5.0f), Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f),
                          sr::radians(60.0f), 16.0f / 9.0f, 0.1f, 100.0f);
  const Vec4 viewOrigin = camera.viewMatrix() * Vec4(0.0f, 0.0f, 0.0f, 1.0f);
  check(nearlyEqual(viewOrigin.xyz(), Vec3(0.0f, 0.0f, -5.0f)),
        "camera view matrix moves target into view space", __FILE__, __LINE__);
  const Vec4 cameraClip = camera.viewProjectionMatrix() * Vec4(0.0f, 0.0f, 0.0f, 1.0f);
  check(nearlyEqual(cameraClip.x / cameraClip.w, 0.0f) &&
            nearlyEqual(cameraClip.y / cameraClip.w, 0.0f),
        "camera view-projection maps its target to screen center", __FILE__, __LINE__);

  sr::Camera movingCamera(Vec3(0.0f, 0.0f, 5.0f), Vec3(0.0f, 0.0f, 0.0f));
  movingCamera.moveLocal(Vec3(1.0f, 2.0f, 3.0f));
  check(nearlyEqual(movingCamera.position(), Vec3(1.0f, 2.0f, 2.0f)) &&
            nearlyEqual(movingCamera.target(), Vec3(1.0f, 2.0f, -3.0f)),
        "camera local movement translates position and target together", __FILE__, __LINE__);

  sr::Camera lookingCamera(Vec3(0.0f, 0.0f, 5.0f), Vec3(0.0f, 0.0f, 0.0f));
  lookingCamera.rotate(sr::radians(90.0f), 0.0f);
  check(nearlyEqual(lookingCamera.position(), Vec3(0.0f, 0.0f, 5.0f)) &&
            nearlyEqual(lookingCamera.target(), Vec3(5.0f, 0.0f, 5.0f)),
        "camera yaw rotates the view around its position", __FILE__, __LINE__);
  lookingCamera.rotate(0.0f, sr::radians(180.0f));
  const Vec3 lookDirection = sr::normalize(lookingCamera.target() - lookingCamera.position());
  check(lookDirection.y < 0.0f && lookDirection.y > -1.0f,
        "camera pitch is clamped before reaching a pole", __FILE__, __LINE__);
  const float originalFov = lookingCamera.verticalFovRadians();
  lookingCamera.zoom(sr::radians(5.0f));
  check(nearlyEqual(lookingCamera.verticalFovRadians(), originalFov - sr::radians(5.0f)),
        "camera zoom narrows the field of view", __FILE__, __LINE__);
  lookingCamera.zoom(sr::radians(100.0f));
  check(nearlyEqual(lookingCamera.verticalFovRadians(), sr::radians(20.0f)),
        "camera zoom clamps the field of view", __FILE__, __LINE__);
}

void testFramebuffer() {
  sr::Framebuffer framebuffer(8, 4);
  check(framebuffer.width() == 8 && framebuffer.height() == 4, "framebuffer dimensions",
        __FILE__, __LINE__);

  framebuffer.clear(sr::rgba(10, 20, 30));
  check(framebuffer.data()[0] == sr::rgba(10, 20, 30), "clear fills every pixel", __FILE__,
        __LINE__);

  framebuffer.setPixel(1, 1, sr::rgba(1, 2, 3));
  check(framebuffer.data()[1 * 8 + 1] == sr::rgba(1, 2, 3), "setPixel uses row-major indexing",
        __FILE__, __LINE__);

  framebuffer.setPixel(-1, 0, sr::rgba(255, 0, 0));
  framebuffer.setPixel(8, 0, sr::rgba(255, 0, 0));
  check(framebuffer.data()[0] == sr::rgba(10, 20, 30), "out-of-bounds writes are ignored", __FILE__,
        __LINE__);

  check(std::isinf(framebuffer.depthAt(0, 0)), "depth starts at infinity", __FILE__, __LINE__);
  check(framebuffer.setPixelDepth(1, 1, 0.75f, sr::rgba(40, 50, 60)),
        "first finite depth write succeeds", __FILE__, __LINE__);
  check(!framebuffer.setPixelDepth(1, 1, 0.75f, sr::rgba(255, 0, 0)),
        "equal depth does not overwrite the first pixel", __FILE__, __LINE__);
  check(!framebuffer.setPixelDepth(1, 1, std::numeric_limits<float>::quiet_NaN(),
                                   sr::rgba(255, 0, 0)),
        "non-finite depth is rejected", __FILE__, __LINE__);
  check(framebuffer.depthAt(1, 1) == 0.75f && framebuffer.data()[1 * 8 + 1] == sr::rgba(40, 50, 60),
        "rejected depth writes leave color and depth unchanged", __FILE__, __LINE__);
  framebuffer.clear(sr::rgba(10, 20, 30));
  check(std::isinf(framebuffer.depthAt(1, 1)) &&
            framebuffer.data()[1 * 8 + 1] == sr::rgba(10, 20, 30),
        "clear resets color and depth", __FILE__, __LINE__);

  sr::Framebuffer resized(2, 2);
  resized = sr::Framebuffer(3, 5);
  check(resized.width() == 3 && resized.height() == 5 && std::isinf(resized.depthAt(2, 4)),
        "resized framebuffer replaces color and depth storage", __FILE__, __LINE__);
}

void testGeometryTypes() {
  const sr::Vertex first{sr::Vec3(-1.0f, -1.0f, 0.0f)};
  const sr::Vertex second{sr::Vec3(1.0f, -1.0f, 0.0f)};
  const sr::Vertex third{sr::Vec3(0.0f, 1.0f, 0.0f)};
  const sr::Triangle triangle{{first, second, third}};

  check(nearlyEqual(triangle.vertices[0].position, first.position) &&
            nearlyEqual(triangle.vertices[1].position, second.position) &&
            nearlyEqual(triangle.vertices[2].position, third.position),
        "triangle preserves vertex order", __FILE__, __LINE__);
  check(nearlyEqual(first.color, sr::Vec3(1.0f, 1.0f, 1.0f)),
        "position-only vertices default to white", __FILE__, __LINE__);
  check(nearlyEqual(first.normal, sr::Vec3(0.0f, 0.0f, 1.0f)),
        "position-only vertices default to a forward normal", __FILE__, __LINE__);

  const sr::Vec3 edge01 = triangle.vertices[1].position - triangle.vertices[0].position;
  const sr::Vec3 edge02 = triangle.vertices[2].position - triangle.vertices[0].position;
  check(nearlyEqual(sr::cross(edge01, edge02), sr::Vec3(0.0f, 0.0f, 4.0f)),
        "counter-clockwise vertices produce a front-facing normal", __FILE__, __LINE__);
}

void testObjLoader() {
  std::istringstream quadObj(
      "# A quad with UVs and one non-unit normal\n"
      "v 0 0 0\n"
      "v 1 0 0\n"
      "v 1 1 0\n"
      "v 0 1 0\n"
      "vt 0 0\n"
      "vt 1 0\n"
      "vt 1 1\n"
      "vt 0 1\n"
      "vn 0 0 2\n"
      "f 1/1/1 2/2/1 3/3/1 4/4/1\n");
  const sr::Mesh quad = sr::loadObj(quadObj);
  check(quad.triangles.size() == 2, "OBJ quad is triangulated as a fan", __FILE__, __LINE__);
  if (quad.triangles.size() == 2) {
    const auto& first = quad.triangles[0].vertices;
    const auto& second = quad.triangles[1].vertices;
    check(nearlyEqual(first[0].position, sr::Vec3(0.0f, 0.0f, 0.0f)) &&
              nearlyEqual(first[1].position, sr::Vec3(1.0f, 0.0f, 0.0f)) &&
              nearlyEqual(first[2].position, sr::Vec3(1.0f, 1.0f, 0.0f)) &&
              nearlyEqual(second[0].position, first[0].position) &&
              nearlyEqual(second[1].position, first[2].position) &&
              nearlyEqual(second[2].position, sr::Vec3(0.0f, 1.0f, 0.0f)),
          "OBJ fan preserves face winding and vertex order", __FILE__, __LINE__);
    check(nearlyEqual(first[1].texCoord.x, 1.0f) && nearlyEqual(first[2].texCoord.y, 1.0f),
          "OBJ texture coordinates are loaded", __FILE__, __LINE__);
    check(nearlyEqual(first[0].normal, sr::Vec3(0.0f, 0.0f, 1.0f)), "OBJ normals are normalized",
          __FILE__, __LINE__);
  }

  std::istringstream negativeIndexObj("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf -4 -3 -2 -1\n");
  const sr::Mesh negativeIndexMesh = sr::loadObj(negativeIndexObj);
  check(negativeIndexMesh.triangles.size() == 2 &&
            nearlyEqual(negativeIndexMesh.triangles[0].vertices[0].position,
                        sr::Vec3(0.0f, 0.0f, 0.0f)) &&
            nearlyEqual(negativeIndexMesh.triangles[0].vertices[0].normal,
                        sr::Vec3(0.0f, 0.0f, 1.0f)),
        "OBJ negative indices and generated face normals are supported", __FILE__, __LINE__);

  std::istringstream invalidObj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 0 1 2\n");
  bool rejectedInvalidIndex = false;
  try {
    static_cast<void>(sr::loadObj(invalidObj));
  } catch (const std::runtime_error&) {
    rejectedInvalidIndex = true;
  }
  check(rejectedInvalidIndex, "OBJ zero indices are rejected", __FILE__, __LINE__);
}

bool insideClipVolume(sr::Vec4 point) {
  return point.w >= 0.0f && point.x >= -point.w - 1e-5f && point.x <= point.w + 1e-5f &&
         point.y >= -point.w - 1e-5f && point.y <= point.w + 1e-5f && point.z >= -point.w - 1e-5f &&
         point.z <= point.w + 1e-5f;
}

void testClipper() {
  using sr::Vec4;

  const sr::ClipTriangle inside{{Vec4(-0.5f, -0.5f, 0.0f, 1.0f), Vec4(0.5f, -0.5f, 0.0f, 1.0f),
                                 Vec4(0.0f, 0.5f, 0.0f, 1.0f)}};
  const auto unchanged = sr::clipTriangle(inside);
  check(unchanged.size() == 1 && unchanged[0][0].x == inside[0].x &&
            unchanged[0][1].y == inside[1].y && unchanged[0][2].y == inside[2].y,
        "triangle inside clip volume is preserved", __FILE__, __LINE__);

  const auto checkCrossing = [&](const sr::ClipTriangle& triangle, const char* label) {
    const auto clipped = sr::clipTriangle(triangle);
    check(!clipped.empty(), label, __FILE__, __LINE__);
    for (const auto& output : clipped) {
      for (const Vec4 vertex : output) {
        check(insideClipVolume(vertex), "clipped vertices are in the clip volume", __FILE__,
              __LINE__);
      }
    }
  };

  const sr::ClipTriangle crossesLeft{{Vec4(-2.0f, 0.0f, 0.0f, 1.0f), inside[1], inside[2]}};
  const auto leftClipped = sr::clipTriangle(crossesLeft);
  check(leftClipped.size() == 2, "left-plane clipping triangulates the visible polygon", __FILE__,
        __LINE__);
  const sr::ClipAttributeTriangle attributedCrossing{{
      {Vec4(-2.0f, 0.0f, 0.0f, 1.0f),
       Vec4(0.0f, 0.0f, 0.0f, 0.0f),
       sr::Vec3(0.0f, 0.0f, 1.0f),
       {0.0f, 0.0f}},
      {inside[1], Vec4(1.0f, 0.0f, 0.0f, 0.0f), sr::Vec3(0.0f, 1.0f, 0.0f), {1.0f, 0.0f}},
      {inside[2], Vec4(0.0f, 1.0f, 0.0f, 0.0f), sr::Vec3(1.0f, 0.0f, 0.0f), {0.0f, 1.0f}},
  }};
  const auto attributedClipped = sr::clipTriangle(attributedCrossing);
  bool foundInterpolatedAttribute = false;
  bool foundInterpolatedNormal = false;
  bool foundInterpolatedTexCoord = false;
  for (const auto& output : attributedClipped) {
    for (const sr::ClipVertex vertex : output) {
      if (nearlyEqual(vertex.position.x, -vertex.position.w) &&
          (nearlyEqual(vertex.attributes.x, 0.4f) || nearlyEqual(vertex.attributes.y, 0.5f))) {
        foundInterpolatedAttribute = true;
      }
      if (nearlyEqual(vertex.position.x, -vertex.position.w) &&
          nearlyEqual(vertex.attributes.x, 0.4f) && nearlyEqual(vertex.normal.y, 0.4f)) {
        foundInterpolatedNormal = true;
      }
      if (nearlyEqual(vertex.position.x, -vertex.position.w) &&
          nearlyEqual(vertex.attributes.x, 0.4f) && nearlyEqual(vertex.texCoord.x, 0.4f)) {
        foundInterpolatedTexCoord = true;
      }
    }
  }
  check(foundInterpolatedAttribute,
        "clip intersections preserve linearly interpolated vertex attributes", __FILE__, __LINE__);
  check(foundInterpolatedNormal, "clip intersections preserve interpolated normals", __FILE__,
        __LINE__);
  check(foundInterpolatedTexCoord, "clip intersections preserve interpolated texture coordinates",
        __FILE__, __LINE__);
  checkCrossing(sr::ClipTriangle{{Vec4(2.0f, 0.0f, 0.0f, 1.0f), inside[1], inside[2]}},
                "right-plane crossing keeps its visible portion");
  checkCrossing(sr::ClipTriangle{{Vec4(0.0f, -2.0f, 0.0f, 1.0f), inside[1], inside[2]}},
                "bottom-plane crossing keeps its visible portion");
  checkCrossing(sr::ClipTriangle{{Vec4(0.0f, 2.0f, 0.0f, 1.0f), inside[1], inside[2]}},
                "top-plane crossing keeps its visible portion");
  const sr::ClipTriangle crossesNear{{Vec4(0.0f, 0.0f, -2.0f, 1.0f), inside[1], inside[2]}};
  checkCrossing(crossesNear, "near-plane crossing keeps its visible portion");
  checkCrossing(sr::ClipTriangle{{Vec4(0.0f, 0.0f, 2.0f, 1.0f), inside[1], inside[2]}},
                "far-plane crossing keeps its visible portion");

  const sr::ClipTriangle outside{
      {Vec4(2.0f, -0.2f, 0.0f, 1.0f), Vec4(2.0f, 0.2f, 0.0f, 1.0f), Vec4(2.0f, 0.0f, 0.5f, 1.0f)}};
  check(sr::clipTriangle(outside).empty(), "triangle outside clip volume is discarded", __FILE__,
        __LINE__);

  const sr::ClipTriangle nonFinite{
      {Vec4(std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f, 1.0f), inside[1], inside[2]}};
  check(sr::clipTriangle(nonFinite).empty(), "non-finite triangle is discarded", __FILE__,
        __LINE__);
}

void testRasterizerSharedEdgeCoverage() {
  sr::Framebuffer framebuffer(4, 4);
  const sr::Color background = sr::rgba(0, 0, 0);
  const sr::Color firstColor = sr::rgba(255, 0, 0);
  const sr::Color secondColor = sr::rgba(0, 255, 0);
  framebuffer.clear(background);

  sr::rasterizeTriangle(framebuffer, {0.0f, 0.0f}, {4.0f, 0.0f}, {4.0f, 4.0f}, firstColor);
  sr::rasterizeTriangle(framebuffer, {0.0f, 0.0f}, {4.0f, 4.0f}, {0.0f, 4.0f}, secondColor);

  for (int y = 0; y < framebuffer.height(); ++y) {
    for (int x = 0; x < framebuffer.width(); ++x) {
      const sr::Color pixel = framebuffer.data()[y * framebuffer.width() + x];
      check(pixel != background, "adjacent triangles cover the square without gaps", __FILE__,
            __LINE__);
    }
    check(framebuffer.data()[y * framebuffer.width() + y] == firstColor,
          "shared diagonal belongs to exactly one triangle", __FILE__, __LINE__);
  }
}

void testRasterizerWindingAndClipping() {
  const sr::Color background = sr::rgba(0, 0, 0);
  const sr::Color fill = sr::rgba(80, 120, 200);
  sr::Framebuffer clockwise(5, 5);
  sr::Framebuffer counterClockwise(5, 5);
  clockwise.clear(background);
  counterClockwise.clear(background);

  sr::rasterizeTriangle(clockwise, {0.5f, 0.5f}, {4.5f, 0.5f}, {2.5f, 4.5f}, fill);
  sr::rasterizeTriangle(counterClockwise, {0.5f, 0.5f}, {2.5f, 4.5f}, {4.5f, 0.5f}, fill);
  for (int i = 0; i < 25; ++i) {
    check(clockwise.data()[i] == counterClockwise.data()[i],
          "triangle coverage is independent of winding", __FILE__, __LINE__);
  }

  sr::Framebuffer clipped(4, 4);
  clipped.clear(background);
  sr::rasterizeTriangle(clipped, {-2.0f, -2.0f}, {6.0f, -2.0f}, {-2.0f, 6.0f}, fill);
  check(clipped.data()[0] == fill, "visible part of off-screen triangle is rasterized", __FILE__,
        __LINE__);
  check(clipped.data()[3 * 4 + 3] == background, "pixels outside clipped triangle remain unchanged",
        __FILE__, __LINE__);
}

void testRasterizerDegenerateTriangle() {
  sr::Framebuffer framebuffer(4, 4);
  const sr::Color background = sr::rgba(0, 0, 0);
  framebuffer.clear(background);

  sr::rasterizeTriangle(framebuffer, {0.0f, 0.0f}, {2.0f, 2.0f}, {4.0f, 4.0f},
                        sr::rgba(255, 255, 255));
  for (int i = 0; i < 16; ++i) {
    check(framebuffer.data()[i] == background, "degenerate triangles draw no pixels", __FILE__,
          __LINE__);
  }
}

void testRasterizerDepthTesting() {
  const sr::Vec2 a(0.0f, 0.0f);
  const sr::Vec2 b(4.0f, 0.0f);
  const sr::Vec2 c(0.0f, 4.0f);
  const sr::Color background = sr::rgba(0, 0, 0);
  const sr::Color nearColor = sr::rgba(0, 255, 0);
  const sr::Color farColor = sr::rgba(255, 0, 0);

  sr::Framebuffer framebuffer(4, 4);
  framebuffer.clear(background);
  sr::rasterizeTriangle(framebuffer, a, b, c, 0.8f, farColor);
  sr::rasterizeTriangle(framebuffer, a, b, c, 0.2f, nearColor);
  check(framebuffer.data()[0] == nearColor && framebuffer.depthAt(0, 0) == 0.2f,
        "near triangle replaces previously drawn far triangle", __FILE__, __LINE__);

  sr::rasterizeTriangle(framebuffer, a, b, c, 0.8f, farColor);
  check(framebuffer.data()[0] == nearColor && framebuffer.depthAt(0, 0) == 0.2f,
        "far triangle cannot overwrite a nearer triangle", __FILE__, __LINE__);

  framebuffer.clear(background);
  sr::rasterizeTriangle(framebuffer, a, b, c, std::numeric_limits<float>::infinity(), farColor);
  check(framebuffer.data()[0] == background && std::isinf(framebuffer.depthAt(0, 0)),
        "triangle with non-finite depth is discarded", __FILE__, __LINE__);
}

void testRasterizerPartialDepthOrdering() {
  const sr::Vec2 a(0.0f, 0.0f);
  const sr::Vec2 farB(4.0f, 0.0f);
  const sr::Vec2 farC(0.0f, 4.0f);
  const sr::Vec2 nearB(2.0f, 0.0f);
  const sr::Vec2 nearC(0.0f, 2.0f);
  const sr::Color background = sr::rgba(0, 0, 0);
  const sr::Color nearColor = sr::rgba(0, 255, 0);
  const sr::Color farColor = sr::rgba(255, 0, 0);

  const auto draw = [&](sr::Framebuffer& framebuffer, bool nearFirst) {
    framebuffer.clear(background);
    const auto drawNear = [&] {
      sr::rasterizeTriangle(framebuffer, a, nearB, nearC, 0.2f, nearColor);
    };
    const auto drawFar = [&] {
      sr::rasterizeTriangle(framebuffer, a, farB, farC, 0.8f, farColor);
    };
    if (nearFirst) {
      drawNear();
      drawFar();
    } else {
      drawFar();
      drawNear();
    }
  };

  sr::Framebuffer farFirst(4, 4);
  draw(farFirst, false);
  check(farFirst.data()[0] == nearColor && farFirst.data()[2] == farColor,
        "partial overlap keeps the near triangle and visible far triangle", __FILE__, __LINE__);

  sr::Framebuffer nearFirst(4, 4);
  draw(nearFirst, true);
  check(nearFirst.data()[0] == nearColor && nearFirst.data()[2] == farColor,
        "partial depth ordering is independent of draw order", __FILE__, __LINE__);
}

void testTiledRasterizerMatchesSequentialDrawing() {
  const sr::Color background = sr::rgba(0, 0, 0);
  sr::Color farColor = sr::rgba(255, 0, 0);
  sr::Color nearColor = sr::rgba(0, 255, 0);
  const std::array<sr::RasterVertex, 3> farTriangle{{
      {{0.0f, 0.0f}, 0.8f},
      {{6.0f, 0.0f}, 0.8f},
      {{0.0f, 4.0f}, 0.8f},
  }};
  const std::array<sr::RasterVertex, 3> nearTriangle{{
      {{0.0f, 0.0f}, 0.2f},
      {{3.0f, 0.0f}, 0.2f},
      {{0.0f, 3.0f}, 0.2f},
  }};
  const std::vector<sr::RasterCommand> commands{
      {farTriangle, constantFragmentColor, &farColor, false},
      {nearTriangle, constantFragmentColor, &nearColor, false},
  };

  sr::Framebuffer sequential(6, 4);
  sequential.clear(background);
  for (const sr::RasterCommand& command : commands) {
    sr::rasterizeTriangle(sequential, command.triangle, command.shader, command.userData,
                          command.cullBackFaces);
  }

  sr::Framebuffer tiled(6, 4);
  tiled.clear(background);
  sr::rasterizeTrianglesTiled(tiled, commands, 2, 4);
  for (int y = 0; y < tiled.height(); ++y) {
    for (int x = 0; x < tiled.width(); ++x) {
      const std::size_t index = static_cast<std::size_t>(y) * tiled.width() + x;
      check(tiled.data()[index] == sequential.data()[index],
            "tiled rendering matches sequential color output", __FILE__, __LINE__);
      const float tiledDepth = tiled.depthAt(x, y);
      const float sequentialDepth = sequential.depthAt(x, y);
      check((std::isinf(tiledDepth) && std::isinf(sequentialDepth)) ||
                nearlyEqual(tiledDepth, sequentialDepth),
            "tiled rendering matches sequential depth output", __FILE__, __LINE__);
    }
  }
}

void testRasterizerInterpolatesDepthAndAttributes() {
  const std::array<sr::RasterVertex, 3> triangle{{
      {{0.0f, 0.0f}, 0.2f, 1.0f, {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
      {{4.0f, 0.0f}, 0.6f, 0.5f, {1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
      {{0.0f, 4.0f}, 1.0f, 0.25f, {0.0f, 1.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f}},
  }};

  sr::Framebuffer framebuffer(4, 4);
  framebuffer.clear(sr::rgba(0, 0, 0));
  FragmentCapture capture;
  sr::rasterizeTriangle(framebuffer, triangle, captureFragment, &capture);

  check(capture.count > 0 && capture.capturedFirst, "interpolated rasterizer emits fragments",
        __FILE__, __LINE__);
  check(capture.first.x == 0 && capture.first.y == 0,
        "fragment callback receives covered pixel coordinates", __FILE__, __LINE__);
  check(nearlyEqual(capture.first.depth, 0.35f) && nearlyEqual(framebuffer.depthAt(0, 0), 0.35f),
        "fragment depth is linearly interpolated in screen space", __FILE__, __LINE__);
  check(nearlyEqual(capture.first.attributes.x, 0.0625f / 0.84375f) &&
            nearlyEqual(capture.first.attributes.y, 0.03125f / 0.84375f) &&
            nearlyEqual(capture.first.attributes.w, 0.03125f / 0.84375f),
        "attributes use perspective-correct interpolation", __FILE__, __LINE__);
  check(nearlyEqual(capture.first.normal.x, 0.03125f / 0.84375f) &&
            nearlyEqual(capture.first.normal.y, 0.0625f / 0.84375f) &&
            nearlyEqual(capture.first.normal.z, 0.75f / 0.84375f),
        "surface normals use perspective-correct interpolation", __FILE__, __LINE__);
  check(nearlyEqual(capture.first.texCoord.x, 0.0625f / 0.84375f) &&
            nearlyEqual(capture.first.texCoord.y, 0.03125f / 0.84375f),
        "texture coordinates use perspective-correct interpolation", __FILE__, __LINE__);
  check(framebuffer.data()[0] == sr::rgba(255, 255, 255),
        "shader output is written through depth testing", __FILE__, __LINE__);

  sr::Framebuffer reversed(4, 4);
  reversed.clear(sr::rgba(0, 0, 0));
  FragmentCapture reversedCapture;
  auto reversedTriangle = triangle;
  std::swap(reversedTriangle[1], reversedTriangle[2]);
  sr::rasterizeTriangle(reversed, reversedTriangle, captureFragment, &reversedCapture);
  check(reversedCapture.capturedFirst &&
            nearlyEqual(reversedCapture.first.attributes.x, capture.first.attributes.x) &&
            nearlyEqual(reversedCapture.first.attributes.y, capture.first.attributes.y),
        "attribute interpolation is independent of triangle winding", __FILE__, __LINE__);

  sr::Framebuffer invalid(4, 4);
  invalid.clear(sr::rgba(0, 0, 0));
  FragmentCapture invalidCapture;
  auto invalidTriangle = triangle;
  invalidTriangle[0].reciprocalW = 0.0f;
  sr::rasterizeTriangle(invalid, invalidTriangle, captureFragment, &invalidCapture);
  check(invalidCapture.count == 0 && invalid.data()[0] == sr::rgba(0, 0, 0),
        "invalid reciprocal clip W discards the triangle", __FILE__, __LINE__);
}

void testRasterizerBackFaceCulling() {
  const sr::Vec2 bottomLeft(0.0f, 4.0f);
  const sr::Vec2 bottomRight(4.0f, 4.0f);
  const sr::Vec2 top(2.0f, 0.0f);
  const sr::Color background = sr::rgba(0, 0, 0);
  const sr::Color frontColor = sr::rgba(0, 255, 0);
  const sr::Color backColor = sr::rgba(255, 0, 0);

  sr::Framebuffer framebuffer(4, 4);
  framebuffer.clear(background);
  sr::rasterizeTriangle(framebuffer, bottomLeft, bottomRight, top, frontColor, true);
  sr::rasterizeTriangle(framebuffer, bottomLeft, top, bottomRight, backColor, true);
  check(framebuffer.data()[1 * 4 + 1] == frontColor,
        "CCW front face draws and reversed back face is culled", __FILE__, __LINE__);

  sr::Framebuffer backOnly(4, 4);
  backOnly.clear(background);
  sr::rasterizeTriangle(backOnly, bottomLeft, top, bottomRight, backColor, true);
  for (int i = 0; i < 16; ++i) {
    check(backOnly.data()[i] == background, "back-facing triangle draws no pixels", __FILE__,
          __LINE__);
  }
}

void testRasterizerVertexColors() {
  const std::array<sr::RasterVertex, 3> triangle{{
      {{0.0f, 0.0f}, 0.2f, 1.0f, {1.0f, 0.0f, 0.0f, 1.0f}},
      {{4.0f, 0.0f}, 0.2f, 1.0f, {0.0f, 1.0f, 0.0f, 1.0f}},
      {{0.0f, 4.0f}, 0.2f, 1.0f, {0.0f, 0.0f, 1.0f, 1.0f}},
  }};
  sr::Framebuffer framebuffer(4, 4);
  const sr::Color background = sr::rgba(0, 0, 0);
  framebuffer.clear(background);

  sr::rasterizeColoredTriangle(framebuffer, triangle);
  check(framebuffer.data()[0] == sr::rgba(191, 32, 32),
        "per-vertex colors are interpolated and written to covered pixels", __FILE__, __LINE__);
  check(framebuffer.data()[3 * 4 + 3] == background,
        "pixels outside the colored triangle remain unchanged", __FILE__, __LINE__);
}

void testRasterizerDirectionalLighting() {
  const std::array<sr::RasterVertex, 3> facingLight{{
      {{0.0f, 0.0f}, 0.2f, 1.0f, {1.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}},
      {{4.0f, 0.0f}, 0.2f, 1.0f, {1.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}},
      {{0.0f, 4.0f}, 0.2f, 1.0f, {1.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}},
  }};
  sr::Framebuffer lit(4, 4);
  lit.clear(sr::rgba(0, 0, 0));
  sr::rasterizeLitTriangle(lit, facingLight, {0.0f, 0.0f, 1.0f}, 0.2f);
  check(lit.data()[0] == sr::rgba(255, 0, 0),
        "aligned normal receives full directional illumination", __FILE__, __LINE__);

  auto facingAway = facingLight;
  for (sr::RasterVertex& vertex : facingAway) {
    vertex.normal = {0.0f, 0.0f, -1.0f};
  }
  sr::Framebuffer ambient(4, 4);
  ambient.clear(sr::rgba(0, 0, 0));
  sr::rasterizeLitTriangle(ambient, facingAway, {0.0f, 0.0f, 1.0f}, 0.2f);
  check(ambient.data()[0] == sr::rgba(51, 0, 0), "opposed normal receives ambient light only",
        __FILE__, __LINE__);
}

void testTextureSampling() {
  const sr::Color red = sr::rgba(255, 0, 0);
  const sr::Color green = sr::rgba(0, 255, 0);
  const sr::Color blue = sr::rgba(0, 0, 255);
  const sr::Color white = sr::rgba(255, 255, 255);
  const sr::Texture texture(2, 2, {red, green, blue, white});
  check(texture.sampleNearest({0.0f, 0.0f}) == red &&
            texture.sampleNearest({1.0f, 0.0f}) == green &&
            texture.sampleNearest({0.0f, 1.0f}) == blue &&
            texture.sampleNearest({1.0f, 1.0f}) == white,
        "nearest sampler reads each texture corner", __FILE__, __LINE__);
  check(texture.sampleNearest({-1.0f, 0.5f}) == blue,
        "nearest sampler clamps UV coordinates to the texture edge", __FILE__, __LINE__);
  check(texture.sampleNearest({std::numeric_limits<float>::quiet_NaN(), 0.0f}) ==
            sr::rgba(0, 0, 0, 0),
        "nearest sampler returns transparent black for non-finite UVs", __FILE__, __LINE__);

  const std::array<sr::RasterVertex, 3> triangle{{
      {{0.0f, 0.0f}, 0.2f, 1.0f, {}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}},
      {{4.0f, 0.0f}, 0.2f, 1.0f, {}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}},
      {{0.0f, 4.0f}, 0.2f, 1.0f, {}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}},
  }};
  sr::Framebuffer framebuffer(4, 4);
  framebuffer.clear(sr::rgba(0, 0, 0));
  sr::rasterizeTexturedTriangle(framebuffer, triangle, texture);
  check(framebuffer.data()[2] == green,
        "textured rasterizer samples using interpolated UV coordinates", __FILE__, __LINE__);
}

}  // namespace

int main() {
  testVectorMath();
  testMatrixMath();
  testFramebuffer();
  testGeometryTypes();
  testObjLoader();
  testClipper();
  testRasterizerSharedEdgeCoverage();
  testRasterizerWindingAndClipping();
  testRasterizerDegenerateTriangle();
  testRasterizerDepthTesting();
  testRasterizerPartialDepthOrdering();
  testTiledRasterizerMatchesSequentialDrawing();
  testRasterizerInterpolatesDepthAndAttributes();
  testRasterizerBackFaceCulling();
  testRasterizerVertexColors();
  testRasterizerDirectionalLighting();
  testTextureSampling();

  if (failures != 0) {
    std::fprintf(stderr, "%d check(s) failed\n", failures);
    return 1;
  }

  std::puts("all tests passed");
  return 0;
}
