#pragma once

#include "core/math.h"

namespace sr {

// A right-handed camera looking down its local -Z axis.
class Camera {
 public:
  Camera(Vec3 position = {0.0f, 0.0f, 5.0f}, Vec3 target = {0.0f, 0.0f, 0.0f},
         Vec3 up = {0.0f, 1.0f, 0.0f}, float verticalFovRadians = radians(60.0f),
         float aspectRatio = 16.0f / 9.0f, float nearPlane = 0.1f, float farPlane = 100.0f) noexcept
      : position_(position),
        target_(target),
        up_(up),
        verticalFovRadians_(verticalFovRadians),
        aspectRatio_(aspectRatio),
        nearPlane_(nearPlane),
        farPlane_(farPlane) {}

  Vec3 position() const noexcept { return position_; }
  Vec3 target() const noexcept { return target_; }
  Vec3 up() const noexcept { return up_; }
  float verticalFovRadians() const noexcept { return verticalFovRadians_; }
  float aspectRatio() const noexcept { return aspectRatio_; }
  float nearPlane() const noexcept { return nearPlane_; }
  float farPlane() const noexcept { return farPlane_; }

  void setPosition(Vec3 position) noexcept { position_ = position; }
  void setTarget(Vec3 target) noexcept { target_ = target; }
  void setUp(Vec3 up) noexcept { up_ = up; }
  void setAspectRatio(float aspectRatio) noexcept { aspectRatio_ = aspectRatio; }

  // Moves along the camera's local right, up, and forward axes and keeps its view direction.
  void moveLocal(Vec3 distance) noexcept {
    const Vec3 forward = normalize(target_ - position_);
    const Vec3 right = normalize(cross(forward, up_));
    const Vec3 trueUp = normalize(cross(right, forward));
    const Vec3 movement = right * distance.x + trueUp * distance.y + forward * distance.z;
    position_ += movement;
    target_ += movement;
  }

  Mat4 viewMatrix() const noexcept { return lookAt(position_, target_, up_); }

  Mat4 projectionMatrix() const noexcept {
    return perspective(verticalFovRadians_, aspectRatio_, nearPlane_, farPlane_);
  }

  Mat4 viewProjectionMatrix() const noexcept { return projectionMatrix() * viewMatrix(); }

 private:
  Vec3 position_;
  Vec3 target_;
  Vec3 up_;
  float verticalFovRadians_;
  float aspectRatio_;
  float nearPlane_;
  float farPlane_;
};

}  // namespace sr
