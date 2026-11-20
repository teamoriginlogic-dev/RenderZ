#pragma once

#include <string>

namespace sr {
class Framebuffer;
}

namespace sr::platform {

// Thin SDL2 wrapper used to present a Framebuffer on screen. When the project
// is configured without SDL2, create() fails and callers can fall back to
// headless rendering.
class Window {
 public:
  Window();
  ~Window();

  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;
  Window(Window&&) = delete;
  Window& operator=(Window&&) = delete;

  static bool isSupported() noexcept;

  bool create(int width, int height, const std::string& title);
  void present(const Framebuffer& framebuffer);
  bool shouldClose();
  bool isOpen() const noexcept;
  void close();

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

}  // namespace sr::platform
