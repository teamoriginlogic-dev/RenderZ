#pragma once

#include <filesystem>
#include <vector>

#include "core/math.h"
#include "render/framebuffer.h"

namespace sr {

class Texture {
 public:
  Texture(int width, int height, std::vector<Color> pixels);
  static Texture load(const std::filesystem::path& path);

  int width() const noexcept { return width_; }
  int height() const noexcept { return height_; }

  // UVs use a top-left origin and clamp to the texture edge. Non-finite UVs return transparent
  // black.
  Color sampleNearest(Vec2 uv) const noexcept;

 private:
  int width_;
  int height_;
  std::vector<Color> pixels_;
};

}  // namespace sr
