#include "render/texture.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <utility>

namespace sr {

Texture Texture::load(const std::filesystem::path& path) {
  SDL_Surface* loaded = IMG_Load(path.string().c_str());
  if (loaded == nullptr) {
    throw std::runtime_error("could not load texture '" + path.string() + "': " + IMG_GetError());
  }
  SDL_Surface* converted = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_RGBA32, 0);
  SDL_FreeSurface(loaded);
  if (converted == nullptr) {
    throw std::runtime_error("could not convert texture '" + path.string() +
                             "': " + SDL_GetError());
  }
  std::vector<Color> pixels(static_cast<std::size_t>(converted->w) *
                            static_cast<std::size_t>(converted->h));
  for (int y = 0; y < converted->h; ++y) {
    const auto* row = static_cast<const std::uint8_t*>(converted->pixels) +
                      static_cast<std::size_t>(y) * static_cast<std::size_t>(converted->pitch);
    for (int x = 0; x < converted->w; ++x) {
      std::uint32_t pixel = 0;
      std::memcpy(&pixel, row + static_cast<std::size_t>(x) * 4, 4);
      std::uint8_t r, g, b, a;
      SDL_GetRGBA(pixel, converted->format, &r, &g, &b, &a);
      pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(converted->w) +
             static_cast<std::size_t>(x)] = rgba(r, g, b, a);
    }
  }
  const int width = converted->w;
  const int height = converted->h;
  SDL_FreeSurface(converted);
  return Texture(width, height, std::move(pixels));
}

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
