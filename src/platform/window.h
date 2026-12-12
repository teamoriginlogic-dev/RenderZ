#pragma once

#include <string>

namespace sr {
class Framebuffer;
}

namespace sr::platform {

struct CameraInput {
  float right = 0.0f;
  float up = 0.0f;
  float forward = 0.0f;
  float mouseX = 0.0f;
  float mouseY = 0.0f;
  float zoom = 0.0f;
};

struct WindowSize {
  int width = 0;
  int height = 0;
};

// Thin SDL2 wrapper used to present a Framebuffer on screen.
class Window {
 public:
  Window();
  ~Window();

  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;
  Window(Window&&) = delete;
  Window& operator=(Window&&) = delete;

  bool create(int width, int height, const std::string& title);
  void present(const Framebuffer& framebuffer);
  WindowSize size() const noexcept;
  bool shouldClose();
  bool consumeReloadRequest() noexcept;
  CameraInput cameraInput() const noexcept;
  bool isOpen() const noexcept;
  void close();

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

}  // namespace sr::platform
