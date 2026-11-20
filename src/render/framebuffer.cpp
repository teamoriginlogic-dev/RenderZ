#include "render/framebuffer.h"

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <stdexcept>

namespace sr {

Framebuffer::Framebuffer(int width, int height) : width_(width), height_(height) {
  if (width <= 0 || height <= 0) {
    throw std::invalid_argument("framebuffer dimensions must be positive");
  }
  pixels_.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
}

void Framebuffer::clear(Color color) noexcept { std::fill(pixels_.begin(), pixels_.end(), color); }

void Framebuffer::setPixel(int x, int y, Color color) noexcept {
  if (x < 0 || y < 0 || x >= width_ || y >= height_) {
    return;
  }
  pixels_[static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
          static_cast<std::size_t>(x)] = color;
}

bool Framebuffer::savePPM(const std::string& path) const {
  std::ofstream file(path, std::ios::binary);
  if (!file) {
    return false;
  }

  file << "P6\n" << width_ << ' ' << height_ << "\n255\n";
  for (const Color color : pixels_) {
    const char rgb[3] = {
        static_cast<char>((color >> 16) & 0xFF),
        static_cast<char>((color >> 8) & 0xFF),
        static_cast<char>(color & 0xFF),
    };
    file.write(rgb, sizeof(rgb));
  }

  return static_cast<bool>(file);
}

}  // namespace sr
