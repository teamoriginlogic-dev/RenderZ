#include "render/framebuffer.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>

namespace sr {

Framebuffer::Framebuffer(int width, int height) : width_(width), height_(height) {
  if (width <= 0 || height <= 0) {
    throw std::invalid_argument("framebuffer dimensions must be positive");
  }
  const std::size_t pixelCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
  pixels_.resize(pixelCount);
  depth_.resize(pixelCount, std::numeric_limits<float>::infinity());
}

void Framebuffer::clear(Color color) noexcept {
  std::fill(pixels_.begin(), pixels_.end(), color);
  std::fill(depth_.begin(), depth_.end(), std::numeric_limits<float>::infinity());
}

void Framebuffer::setPixel(int x, int y, Color color) noexcept {
  if (x < 0 || y < 0 || x >= width_ || y >= height_) {
    return;
  }
  pixels_[static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
          static_cast<std::size_t>(x)] = color;
}

bool Framebuffer::setPixelDepth(int x, int y, float depth, Color color) noexcept {
  if (x < 0 || y < 0 || x >= width_ || y >= height_ || !std::isfinite(depth)) {
    return false;
  }

  const std::size_t index =
      static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(x);
  if (depth >= depth_[index]) {
    return false;
  }

  depth_[index] = depth;
  pixels_[index] = color;
  return true;
}

float Framebuffer::depthAt(int x, int y) const noexcept {
  if (x < 0 || y < 0 || x >= width_ || y >= height_) {
    return std::numeric_limits<float>::infinity();
  }

  return depth_[static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
                static_cast<std::size_t>(x)];
}

}  // namespace sr
