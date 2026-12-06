#pragma once

#include <filesystem>
#include <istream>
#include <vector>

#include "render/geometry.h"

namespace sr {

struct Mesh {
  std::vector<Triangle> triangles;
};

// Loads OBJ positions, UVs, normals, and faces. Polygon faces are triangulated as a fan.
Mesh loadObj(std::istream& input);
Mesh loadObj(const std::filesystem::path& path);

}  // namespace sr
