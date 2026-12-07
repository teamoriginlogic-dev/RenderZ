#pragma once

#include <filesystem>
#include <istream>
#include <string>
#include <vector>

#include "render/geometry.h"

namespace sr {

struct MeshMaterial {
  std::string name;
  Vec3 diffuseColor{1.0f, 1.0f, 1.0f};
  std::filesystem::path diffuseMap;
};

struct Mesh {
  std::vector<Triangle> triangles;
  std::vector<MeshMaterial> materials;
};

// Loads OBJ positions, optional vertex colors, UVs, normals, and faces. Polygon faces are
// triangulated as a fan. The path overload also resolves mtllib references relative to the OBJ.
Mesh loadObj(std::istream& input);
Mesh loadObj(const std::filesystem::path& path);

}  // namespace sr
