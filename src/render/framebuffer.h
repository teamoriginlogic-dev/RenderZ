#pragma once

#include <cstdint>
#include <vector>

namespace sr {

// 0xAARRGGBB, matching SDL_PIXELFORMAT_ARGB8888.
using Color = std::uint32_t;

constexpr Color rgba(std::uint8_t r, std::uint8_t g, std::uint8_t b, std::uint8_t a = 255) noexcept {
  return (static_cast<Color>(a) << 24) | (static_cast<Color>(r) << 16) |
         (static_cast<Color>(g) << 8) | static_cast<Color>(b);
}

class Framebuffer {
 public:
  Framebuffer(int width, int height);

  int width() const noexcept { return width_; }
  int height() const noexcept { return height_; }

  Color* data() noexcept { return pixels_.data(); }
  const Color* data() const noexcept { return pixels_.data(); }

  void clear(Color color) noexcept;
  void setPixel(int x, int y, Color color) noexcept;
  // Smaller finite depths are nearer. Equal depths keep the first pixel written.
  bool setPixelDepth(int x, int y, float depth, Color color) noexcept;
  float depthAt(int x, int y) const noexcept;

 private:
  int width_;
  int height_;
  std::vector<Color> pixels_;
  std::vector<float> depth_;
};

}  // namespace sr
