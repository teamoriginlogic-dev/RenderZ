#pragma once

#include <cstdint>
#include <string>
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

  // Writes a binary PPM (P6) image. Returns false if the file cannot be written.
  bool savePPM(const std::string& path) const;

 private:
  int width_;
  int height_;
  std::vector<Color> pixels_;
};

}  // namespace sr
