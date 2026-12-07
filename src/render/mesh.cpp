#include "render/mesh.h"

#include <charconv>
#include <cmath>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sr {
namespace {

struct FaceIndex {
  std::size_t position;
  std::optional<std::size_t> texCoord;
  std::optional<std::size_t> normal;
};

[[noreturn]] void parseError(std::size_t lineNumber, const char* message) {
  throw std::runtime_error("OBJ line " + std::to_string(lineNumber) + ": " + message);
}

std::optional<int> parseIndex(std::string_view field, bool required, std::size_t lineNumber) {
  if (field.empty()) {
    if (required) {
      parseError(lineNumber, "face vertex is missing a position index");
    }
    return std::nullopt;
  }

  int index = 0;
  const char* begin = field.data();
  const char* end = begin + field.size();
  const auto result = std::from_chars(begin, end, index);
  if (result.ec != std::errc{} || result.ptr != end || index == 0) {
    parseError(lineNumber, "face index must be a nonzero integer");
  }
  return index;
}

std::size_t resolveIndex(int index, std::size_t count, std::size_t lineNumber) {
  const long long resolved =
      index > 0 ? static_cast<long long>(index) - 1 : static_cast<long long>(count) + index;
  if (resolved < 0 || static_cast<unsigned long long>(resolved) >= count) {
    parseError(lineNumber, "face index is outside the available data");
  }
  return static_cast<std::size_t>(resolved);
}

FaceIndex parseFaceIndex(std::string_view token, std::size_t positionCount,
                         std::size_t texCoordCount, std::size_t normalCount,
                         std::size_t lineNumber) {
  const std::size_t firstSlash = token.find('/');
  const std::size_t secondSlash = firstSlash == std::string_view::npos
                                      ? std::string_view::npos
                                      : token.find('/', firstSlash + 1);
  if (secondSlash != std::string_view::npos &&
      token.find('/', secondSlash + 1) != std::string_view::npos) {
    parseError(lineNumber, "face vertex has too many index fields");
  }

  const std::string_view positionField = token.substr(0, firstSlash);
  const auto positionIndex = parseIndex(positionField, true, lineNumber);
  FaceIndex result{resolveIndex(*positionIndex, positionCount, lineNumber), std::nullopt,
                   std::nullopt};
  if (firstSlash == std::string_view::npos) {
    return result;
  }

  const std::size_t texCoordStart = firstSlash + 1;
  const std::size_t texCoordLength = secondSlash == std::string_view::npos
                                         ? token.size() - texCoordStart
                                         : secondSlash - texCoordStart;
  const auto texCoordIndex =
      parseIndex(token.substr(texCoordStart, texCoordLength), false, lineNumber);
  if (texCoordIndex.has_value()) {
    result.texCoord = resolveIndex(*texCoordIndex, texCoordCount, lineNumber);
  }

  if (secondSlash != std::string_view::npos) {
    const auto normalIndex = parseIndex(token.substr(secondSlash + 1), false, lineNumber);
    if (normalIndex.has_value()) {
      result.normal = resolveIndex(*normalIndex, normalCount, lineNumber);
    }
  }
  return result;
}

bool isFinite(Vec3 value) noexcept {
  return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

std::size_t getOrCreateMaterial(const std::string& name, Mesh& mesh,
                                std::unordered_map<std::string, std::size_t>& materialIndices) {
  const auto found = materialIndices.find(name);
  if (found != materialIndices.end()) {
    return found->second;
  }
  const std::size_t index = mesh.materials.size();
  mesh.materials.push_back({name, {1.0f, 1.0f, 1.0f}, {}});
  materialIndices.emplace(name, index);
  return index;
}

Vertex makeVertex(const FaceIndex& index, const std::vector<Vec3>& positions,
                  const std::vector<Vec3>& colors, const std::vector<Vec2>& texCoords,
                  const std::vector<Vec3>& normals, Vec3 faceNormal) {
  Vertex result;
  result.position = positions[index.position];
  result.color = colors[index.position];
  result.normal = faceNormal;
  if (index.texCoord.has_value()) {
    result.texCoord = texCoords[*index.texCoord];
  }
  if (index.normal.has_value()) {
    const Vec3 fileNormal = normalize(normals[*index.normal]);
    result.normal = length(fileNormal) > 0.0f ? fileNormal : faceNormal;
  }
  return result;
}

void loadMtl(const std::filesystem::path& path, Mesh& mesh,
             std::unordered_map<std::string, std::size_t>& materialIndices) {
  std::ifstream input(path);
  if (!input) {
    throw std::runtime_error("could not open MTL file: " + path.string());
  }

  std::optional<std::size_t> currentMaterial;
  std::string line;
  std::size_t lineNumber = 0;
  while (std::getline(input, line)) {
    ++lineNumber;
    std::istringstream lineStream(line);
    std::string command;
    if (!(lineStream >> command) || command.starts_with('#')) {
      continue;
    }

    if (command == "newmtl") {
      lineStream >> std::ws;
      std::string name;
      std::getline(lineStream, name);
      if (name.empty()) {
        throw std::runtime_error("MTL line " + std::to_string(lineNumber) +
                                 ": material name is missing");
      }
      currentMaterial = getOrCreateMaterial(name, mesh, materialIndices);
    } else if (command == "Kd") {
      Vec3 diffuseColor;
      if (!currentMaterial.has_value() ||
          !(lineStream >> diffuseColor.x >> diffuseColor.y >> diffuseColor.z) ||
          !isFinite(diffuseColor)) {
        throw std::runtime_error("MTL line " + std::to_string(lineNumber) +
                                 ": Kd requires three finite components after newmtl");
      }
      mesh.materials[*currentMaterial].diffuseColor = diffuseColor;
    } else if (command == "map_Kd") {
      if (!currentMaterial.has_value()) {
        throw std::runtime_error("MTL line " + std::to_string(lineNumber) +
                                 ": map_Kd requires a preceding newmtl");
      }
      lineStream >> std::ws;
      std::string mapName;
      std::getline(lineStream, mapName);
      if (mapName.empty()) {
        throw std::runtime_error("MTL line " + std::to_string(lineNumber) +
                                 ": map_Kd requires a filename");
      }
      mesh.materials[*currentMaterial].diffuseMap = path.parent_path() / mapName;
    }
  }

  if (input.bad()) {
    throw std::runtime_error("failed while reading MTL file: " + path.string());
  }
}

Mesh loadObj(std::istream& input, const std::filesystem::path& basePath) {
  std::vector<Vec3> positions;
  std::vector<Vec3> colors;
  std::vector<Vec2> texCoords;
  std::vector<Vec3> normals;
  Mesh mesh;
  std::unordered_map<std::string, std::size_t> materialIndices;
  std::optional<std::size_t> currentMaterial;
  std::string line;
  std::size_t lineNumber = 0;

  while (std::getline(input, line)) {
    ++lineNumber;
    std::istringstream lineStream(line);
    std::string command;
    if (!(lineStream >> command) || command.starts_with('#')) {
      continue;
    }

    if (command == "v") {
      std::vector<float> values;
      float value = 0.0f;
      while (lineStream >> value) {
        values.push_back(value);
      }
      if (!lineStream.eof() ||
          (values.size() != 3 && values.size() != 4 && values.size() != 6 && values.size() != 7)) {
        parseError(lineNumber, "vertex requires xyz, optional w, and optional RGB components");
      }
      Vec3 position(values[0], values[1], values[2]);
      Vec3 color(1.0f, 1.0f, 1.0f);
      if (values.size() == 4 || values.size() == 7) {
        if (!std::isfinite(values[3]) || values[3] == 0.0f) {
          parseError(lineNumber, "vertex w component must be finite and nonzero");
        }
        position = position / values[3];
      }
      const std::size_t colorStart = values.size() == 6 ? 3 : 4;
      if (values.size() == 6 || values.size() == 7) {
        color = {values[colorStart], values[colorStart + 1], values[colorStart + 2]};
      }
      if (!isFinite(position) || !isFinite(color)) {
        parseError(lineNumber, "position and color components must be finite");
      }
      positions.push_back(position);
      colors.push_back(color);
    } else if (command == "vt") {
      Vec2 texCoord;
      if (!(lineStream >> texCoord.x >> texCoord.y) || !std::isfinite(texCoord.x) ||
          !std::isfinite(texCoord.y)) {
        parseError(lineNumber, "texture coordinate requires two finite components");
      }
      texCoords.push_back(texCoord);
    } else if (command == "vn") {
      Vec3 normal;
      if (!(lineStream >> normal.x >> normal.y >> normal.z) || !isFinite(normal)) {
        parseError(lineNumber, "normal requires three finite components");
      }
      normals.push_back(normal);
    } else if (command == "mtllib") {
      if (basePath.empty()) {
        parseError(lineNumber, "mtllib requires loading the OBJ from a file path");
      }
      std::string libraryName;
      bool foundLibrary = false;
      while (lineStream >> libraryName) {
        loadMtl(basePath / libraryName, mesh, materialIndices);
        foundLibrary = true;
      }
      if (!foundLibrary) {
        parseError(lineNumber, "mtllib requires at least one filename");
      }
    } else if (command == "usemtl") {
      lineStream >> std::ws;
      std::string name;
      std::getline(lineStream, name);
      if (name.empty()) {
        parseError(lineNumber, "usemtl requires a material name");
      }
      currentMaterial = getOrCreateMaterial(name, mesh, materialIndices);
    } else if (command == "f") {
      std::vector<FaceIndex> face;
      std::string token;
      while (lineStream >> token) {
        if (token.starts_with('#')) {
          break;
        }
        face.push_back(
            parseFaceIndex(token, positions.size(), texCoords.size(), normals.size(), lineNumber));
      }
      if (face.size() < 3) {
        parseError(lineNumber, "face requires at least three vertices");
      }

      const Vec3 p0 = positions[face[0].position];
      const Vec3 p1 = positions[face[1].position];
      const Vec3 p2 = positions[face[2].position];
      const Vec3 computedNormal = normalize(cross(p1 - p0, p2 - p0));
      const Vec3 faceNormal =
          length(computedNormal) > 0.0f ? computedNormal : Vec3(0.0f, 0.0f, 1.0f);
      for (std::size_t i = 1; i + 1 < face.size(); ++i) {
        Triangle triangle{
            {makeVertex(face[0], positions, colors, texCoords, normals, faceNormal),
             makeVertex(face[i], positions, colors, texCoords, normals, faceNormal),
             makeVertex(face[i + 1], positions, colors, texCoords, normals, faceNormal)},
            currentMaterial};
        mesh.triangles.push_back(std::move(triangle));
      }
    }
  }

  if (input.bad()) {
    throw std::runtime_error("failed while reading OBJ input");
  }
  return mesh;
}

}  // namespace

Mesh loadObj(std::istream& input) {
  return loadObj(input, {});
}

Mesh loadObj(const std::filesystem::path& path) {
  std::ifstream input(path);
  if (!input) {
    throw std::runtime_error("could not open OBJ file: " + path.string());
  }
  const std::filesystem::path basePath = path.has_parent_path() ? path.parent_path() : ".";
  return loadObj(input, basePath);
}

}  // namespace sr
