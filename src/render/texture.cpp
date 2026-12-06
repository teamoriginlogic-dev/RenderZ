#include "render/texture.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace sr {

Texture::Texture(int width, int height, std::vector<Color> pixels)
    : width_(width), height_(height), pixels_(std::move(pixels)) {
  if (width <= 0 || height <= 0) {
    throw std::invalid_argument("texture dimensions must be positive");
  }
  const std::size_t expectedSize =
      static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
  if (pixels_.size() != expectedSize) {
    throw std::invalid_argument("texture pixel count must match its dimensions");
  }
}

Color Texture::sampleNearest(Vec2 uv) const noexcept {
  if (!std::isfinite(uv.x) || !std::isfinite(uv.y)) {
    return rgba(0, 0, 0, 0);
  }

  const float u = std::clamp(uv.x, 0.0f, 1.0f);
  const float v = std::clamp(uv.y, 0.0f, 1.0f);
  const int x = static_cast<int>(std::lround(u * static_cast<float>(width_ - 1)));
  const int y = static_cast<int>(std::lround(v * static_cast<float>(height_ - 1)));
  return pixels_[static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
                 static_cast<std::size_t>(x)];
}

}  // namespace sr
