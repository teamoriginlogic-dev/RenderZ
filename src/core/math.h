#pragma once

#include <cmath>

namespace sr {

inline constexpr float kPi = 3.14159265358979323846f;

inline constexpr float radians(float degrees) noexcept {
  return degrees * (kPi / 180.0f);
}

struct Vec2 {
  float x = 0.0f;
  float y = 0.0f;
};

struct Vec3 {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;

  constexpr Vec3() = default;
  constexpr Vec3(float x, float y, float z) noexcept : x(x), y(y), z(z) {}
  explicit constexpr Vec3(float scalar) noexcept : x(scalar), y(scalar), z(scalar) {}
};

constexpr Vec3 operator+(Vec3 a, Vec3 b) noexcept { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
constexpr Vec3 operator-(Vec3 a, Vec3 b) noexcept { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
constexpr Vec3 operator-(Vec3 v) noexcept { return {-v.x, -v.y, -v.z}; }
constexpr Vec3 operator*(Vec3 v, float s) noexcept { return {v.x * s, v.y * s, v.z * s}; }
constexpr Vec3 operator*(float s, Vec3 v) noexcept { return v * s; }
constexpr Vec3 operator/(Vec3 v, float s) noexcept { return v * (1.0f / s); }

constexpr Vec3& operator+=(Vec3& a, Vec3 b) noexcept {
  a = a + b;
  return a;
}

constexpr float dot(Vec3 a, Vec3 b) noexcept { return a.x * b.x + a.y * b.y + a.z * b.z; }

constexpr Vec3 cross(Vec3 a, Vec3 b) noexcept {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

inline float length(Vec3 v) noexcept { return std::sqrt(dot(v, v)); }

inline Vec3 normalize(Vec3 v) noexcept {
  const float len = length(v);
  return len > 0.0f ? v / len : Vec3{};
}

constexpr Vec3 lerp(Vec3 a, Vec3 b, float t) noexcept { return a + (b - a) * t; }

struct Vec4 {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float w = 0.0f;

  constexpr Vec4() = default;
  constexpr Vec4(float x, float y, float z, float w) noexcept : x(x), y(y), z(z), w(w) {}
  constexpr Vec4(Vec3 v, float w) noexcept : x(v.x), y(v.y), z(v.z), w(w) {}

  constexpr Vec3 xyz() const noexcept { return {x, y, z}; }
};

// Row-major storage. Vectors are treated as columns, so transforms are written
// as `matrix * vector`.
struct Mat4 {
  float m[4][4]{};

  static constexpr Mat4 identity() noexcept {
    Mat4 result;
    result.m[0][0] = 1.0f;
    result.m[1][1] = 1.0f;
    result.m[2][2] = 1.0f;
    result.m[3][3] = 1.0f;
    return result;
  }

  constexpr float& operator()(int row, int col) noexcept { return m[row][col]; }
  constexpr float operator()(int row, int col) const noexcept { return m[row][col]; }
};

constexpr Mat4 operator*(const Mat4& a, const Mat4& b) noexcept {
  Mat4 result;
  for (int row = 0; row < 4; ++row) {
    for (int col = 0; col < 4; ++col) {
      float sum = 0.0f;
      for (int k = 0; k < 4; ++k) {
        sum += a.m[row][k] * b.m[k][col];
      }
      result.m[row][col] = sum;
    }
  }
  return result;
}

constexpr Vec4 operator*(const Mat4& a, const Vec4& v) noexcept {
  return {
      a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z + a.m[0][3] * v.w,
      a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z + a.m[1][3] * v.w,
      a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z + a.m[2][3] * v.w,
      a.m[3][0] * v.x + a.m[3][1] * v.y + a.m[3][2] * v.z + a.m[3][3] * v.w,
  };
}

inline Mat4 translation(Vec3 t) noexcept {
  Mat4 result = Mat4::identity();
  result.m[0][3] = t.x;
  result.m[1][3] = t.y;
  result.m[2][3] = t.z;
  return result;
}

inline Mat4 scaling(Vec3 s) noexcept {
  Mat4 result = Mat4::identity();
  result.m[0][0] = s.x;
  result.m[1][1] = s.y;
  result.m[2][2] = s.z;
  return result;
}

inline Mat4 rotationX(float angleRadians) noexcept {
  const float cosine = std::cos(angleRadians);
  const float sine = std::sin(angleRadians);
  Mat4 result = Mat4::identity();
  result.m[1][1] = cosine;
  result.m[1][2] = -sine;
  result.m[2][1] = sine;
  result.m[2][2] = cosine;
  return result;
}

inline Mat4 rotationY(float angleRadians) noexcept {
  const float cosine = std::cos(angleRadians);
  const float sine = std::sin(angleRadians);
  Mat4 result = Mat4::identity();
  result.m[0][0] = cosine;
  result.m[0][2] = sine;
  result.m[2][0] = -sine;
  result.m[2][2] = cosine;
  return result;
}

inline Mat4 rotationZ(float angleRadians) noexcept {
  const float cosine = std::cos(angleRadians);
  const float sine = std::sin(angleRadians);
  Mat4 result = Mat4::identity();
  result.m[0][0] = cosine;
  result.m[0][1] = -sine;
  result.m[1][0] = sine;
  result.m[1][1] = cosine;
  return result;
}

// Applies scale, then X/Y/Z rotation, then translation to column vectors.
inline Mat4 modelMatrix(Vec3 position, Vec3 rotationRadians, Vec3 scaleFactors) noexcept {
  return translation(position) * rotationZ(rotationRadians.z) * rotationY(rotationRadians.y) *
         rotationX(rotationRadians.x) * scaling(scaleFactors);
}

inline Mat4 lookAt(Vec3 eye, Vec3 target, Vec3 up) noexcept {
  const Vec3 forward = normalize(target - eye);
  const Vec3 right = normalize(cross(forward, up));
  const Vec3 trueUp = cross(right, forward);

  Mat4 result = Mat4::identity();
  result.m[0][0] = right.x;
  result.m[0][1] = right.y;
  result.m[0][2] = right.z;
  result.m[0][3] = -dot(right, eye);
  result.m[1][0] = trueUp.x;
  result.m[1][1] = trueUp.y;
  result.m[1][2] = trueUp.z;
  result.m[1][3] = -dot(trueUp, eye);
  result.m[2][0] = -forward.x;
  result.m[2][1] = -forward.y;
  result.m[2][2] = -forward.z;
  result.m[2][3] = dot(forward, eye);
  return result;
}

// Right-handed perspective projection with z in [-1, 1] (OpenGL convention).
inline Mat4 perspective(float fovYRadians, float aspect, float nearPlane, float farPlane) noexcept {
  const float focal = 1.0f / std::tan(fovYRadians * 0.5f);

  Mat4 result;
  result.m[0][0] = focal / aspect;
  result.m[1][1] = focal;
  result.m[2][2] = (farPlane + nearPlane) / (nearPlane - farPlane);
  result.m[2][3] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
  result.m[3][2] = -1.0f;
  return result;
}

}  // namespace sr
