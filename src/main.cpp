#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>

#include "core/math.h"
#include "platform/window.h"
#include "render/camera.h"
#include "render/clipper.h"
#include "render/framebuffer.h"
#include "render/geometry.h"
#include "render/mesh.h"
#include "render/rasterizer.h"
#include "render/raytracer.h"
#include "render/texture.h"

namespace {

struct Options {
  int width = 960;
  int height = 540;
  int frames = 0;
  bool showHelp = false;
  bool rayTracing = false;
  std::filesystem::path modelPath;
};

struct ModelAssets {
  sr::Mesh mesh;
  std::vector<std::unique_ptr<sr::Texture>> textures;
  std::vector<const sr::Texture*> texturePointers;
};

ModelAssets loadModelAssets(const std::filesystem::path& modelPath) {
  ModelAssets assets;
  assets.mesh = sr::loadObj(modelPath);
  assets.textures.resize(assets.mesh.materials.size());
  for (std::size_t i = 0; i < assets.mesh.materials.size(); ++i) {
    if (!assets.mesh.materials[i].diffuseMap.empty()) {
      assets.textures[i] =
          std::make_unique<sr::Texture>(sr::Texture::load(assets.mesh.materials[i].diffuseMap));
    }
  }
  assets.texturePointers.reserve(assets.textures.size());
  for (const auto& texture : assets.textures) {
    assets.texturePointers.push_back(texture.get());
  }
  return assets;
}

void printUsage(const char* program) {
  std::printf(
      "usage: %s --model <path> [options]\n"
      "\n"
      "  --model <path>     Wavefront OBJ mesh to view (required)\n"
      "  --width <pixels>   framebuffer width (default 960)\n"
      "  --height <pixels>  framebuffer height (default 540)\n"
      "  --frames <count>   stop after N frames, 0 runs until closed (default 0)\n"
      "  --raytrace         use CPU ray tracing instead of rasterization\n"
      "  WASD               move forward, backward, left, and right\n"
      "  Q / E              move down and up\n"
      "  --help             show this message\n",
      program);
}

bool parseInteger(const char* text, int minimum, int& value) {
  char* end = nullptr;
  const long parsed = std::strtol(text, &end, 10);
  if (end == text || *end != '\0' || parsed < minimum || parsed > 100000) {
    return false;
  }
  value = static_cast<int>(parsed);
  return true;
}

bool parseArgs(int argc, char** argv, Options& options) {
  for (int i = 1; i < argc; ++i) {
    const std::string_view arg = argv[i];

    if (arg == "--help") {
      options.showHelp = true;
      return true;
    }
    if (arg == "--raytrace") {
      options.rayTracing = true;
      continue;
    }

    if (i + 1 >= argc) {
      std::fprintf(stderr, "error: %s requires a value\n", argv[i]);
      return false;
    }
    const char* value = argv[++i];

    if (arg == "--model") {
      if (value[0] == '\0') {
        std::fprintf(stderr, "error: model path must not be empty\n");
        return false;
      }
      options.modelPath = value;
    } else if (arg == "--width") {
      if (!parseInteger(value, 1, options.width)) {
        std::fprintf(stderr, "error: invalid width '%s'\n", value);
        return false;
      }
    } else if (arg == "--height") {
      if (!parseInteger(value, 1, options.height)) {
        std::fprintf(stderr, "error: invalid height '%s'\n", value);
        return false;
      }
    } else if (arg == "--frames") {
      if (!parseInteger(value, 0, options.frames)) {
        std::fprintf(stderr, "error: invalid frame count '%s'\n", value);
        return false;
      }
    } else {
      std::fprintf(stderr, "error: unknown option '%s'\n", arg.data());
      return false;
    }
  }

  if (options.modelPath.empty()) {
    std::fprintf(stderr, "error: --model <path> is required\n");
    return false;
  }
  return true;
}

sr::Color shadeTexturedLight(const sr::RasterFragment& fragment, void* userData) noexcept {
  const auto& texture = *static_cast<const sr::Texture*>(userData);
  const sr::Color texel = texture.sampleNearest(fragment.texCoord);
  const sr::Vec3 base(fragment.attributes.x * static_cast<float>((texel >> 16) & 0xff) / 255.0f,
                      fragment.attributes.y * static_cast<float>((texel >> 8) & 0xff) / 255.0f,
                      fragment.attributes.z * static_cast<float>(texel & 0xff) / 255.0f);
  const sr::Vec3 lightDirection = sr::normalize(sr::Vec3(-0.4f, 0.7f, 1.0f));
  const float intensity =
      0.18f + 0.82f * std::max(0.0f, sr::dot(sr::normalize(fragment.normal), lightDirection));
  const auto channel = [intensity](float value) {
    return static_cast<std::uint8_t>(std::clamp(std::lround(value * intensity * 255.0f), 0L, 255L));
  };
  return sr::rgba(channel(base.x), channel(base.y), channel(base.z),
                  static_cast<std::uint8_t>((texel >> 24) & 0xff));
}

void renderFrame(sr::Framebuffer& framebuffer, const sr::Camera& camera, const sr::Mesh& mesh,
                 const std::vector<std::unique_ptr<sr::Texture>>& textures) {
  const sr::Color background = sr::rgba(18, 22, 32);
  framebuffer.clear(background);
  const sr::Mat4 view = camera.viewMatrix();
  const sr::Mat4 viewProjection = camera.projectionMatrix() * view;
  sr::DirectionalLight light{sr::normalize(sr::Vec3(-0.4f, 0.7f, 1.0f)), 0.18f};
  std::vector<sr::RasterCommand> commands;

  for (const sr::Triangle& triangle : mesh.triangles) {
    sr::Vec3 diffuseColor(1.0f, 1.0f, 1.0f);
    if (triangle.materialIndex.has_value() && *triangle.materialIndex < mesh.materials.size()) {
      diffuseColor = mesh.materials[*triangle.materialIndex].diffuseColor;
    }
    sr::ClipAttributeTriangle clipVertices{};
    for (std::size_t i = 0; i < triangle.vertices.size(); ++i) {
      const sr::Vertex& vertex = triangle.vertices[i];
      const sr::Vec4 clipPosition = viewProjection * sr::Vec4(vertex.position, 1.0f);
      const sr::Vec3 viewNormal = sr::normalize((view * sr::Vec4(vertex.normal, 0.0f)).xyz());
      const sr::Vec3 color(vertex.color.x * diffuseColor.x, vertex.color.y * diffuseColor.y,
                           vertex.color.z * diffuseColor.z);
      clipVertices[i] = {clipPosition, sr::Vec4(color, 1.0f), viewNormal, vertex.texCoord};
    }

    for (const sr::ClipAttributeTriangle& clipped : sr::clipTriangle(clipVertices)) {
      std::array<sr::RasterVertex, 3> rasterTriangle{};
      bool valid = true;
      for (std::size_t i = 0; i < clipped.size(); ++i) {
        const sr::ClipVertex& vertex = clipped[i];
        if (vertex.position.w <= 0.0f) {
          valid = false;
          break;
        }
        const float reciprocalW = 1.0f / vertex.position.w;
        const float ndcX = vertex.position.x * reciprocalW;
        const float ndcY = vertex.position.y * reciprocalW;
        const float depth = vertex.position.z * reciprocalW;
        const float screenX = (ndcX * 0.5f + 0.5f) * static_cast<float>(framebuffer.width());
        const float screenY = (0.5f - ndcY * 0.5f) * static_cast<float>(framebuffer.height());
        rasterTriangle[i] = {{screenX, screenY}, depth,         reciprocalW,
                             vertex.attributes,  vertex.normal, vertex.texCoord};
      }
      if (valid) {
        const sr::Texture* texture = nullptr;
        if (triangle.materialIndex.has_value() && *triangle.materialIndex < textures.size()) {
          texture = textures[*triangle.materialIndex].get();
        }
        void* shaderData = texture ? static_cast<void*>(const_cast<sr::Texture*>(texture))
                                   : static_cast<void*>(&light);
        commands.push_back({rasterTriangle,
                            texture ? shadeTexturedLight : sr::shadeDirectionalLight, shaderData,
                            true});
      }
    }
  }

  sr::rasterizeTrianglesTiled(framebuffer, commands);
}

}  // namespace

int main(int argc, char** argv) {
  Options options;
  if (!parseArgs(argc, argv, options)) {
    printUsage(argv[0]);
    return 1;
  }
  if (options.showHelp) {
    printUsage(argv[0]);
    return 0;
  }

  ModelAssets assets;
  try {
    assets = loadModelAssets(options.modelPath);
  } catch (const std::exception& error) {
    std::fprintf(stderr, "error: %s\n", error.what());
    return 1;
  }

  sr::Framebuffer framebuffer(options.width, options.height);
  sr::Camera camera({0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, sr::radians(60.0f),
                    static_cast<float>(options.width) / static_cast<float>(options.height));
  sr::platform::Window window;

  if (!window.create(options.width, options.height, "software-renderer")) {
    std::fprintf(stderr, "error: could not create a window\n");
    return 1;
  }

  using Clock = std::chrono::steady_clock;
  auto previousFrame = Clock::now();
  int frame = 0;
  while (true) {
    if (window.shouldClose()) {
      break;
    }

    if (window.consumeReloadRequest()) {
      try {
        ModelAssets reloadedAssets = loadModelAssets(options.modelPath);
        assets = std::move(reloadedAssets);
        std::fprintf(stderr, "reloaded model: %s\n", options.modelPath.string().c_str());
      } catch (const std::exception& error) {
        std::fprintf(stderr, "error reloading model: %s\n", error.what());
      }
    }

    const sr::platform::WindowSize windowSize = window.size();
    if (windowSize.width > 0 && windowSize.height > 0 &&
        (windowSize.width != framebuffer.width() || windowSize.height != framebuffer.height())) {
      framebuffer = sr::Framebuffer(windowSize.width, windowSize.height);
      camera.setAspectRatio(static_cast<float>(windowSize.width) /
                            static_cast<float>(windowSize.height));
    }

    const auto now = Clock::now();
    const float deltaSeconds =
        std::clamp(std::chrono::duration<float>(now - previousFrame).count(), 0.0f, 0.1f);
    previousFrame = now;
    const sr::platform::CameraInput input = window.cameraInput();
    constexpr float mouseSensitivity = 0.0025f;
    camera.rotate(-input.mouseX * mouseSensitivity, -input.mouseY * mouseSensitivity);
    camera.zoom(input.zoom);
    sr::Vec3 movement(input.right, input.up, input.forward);
    if (sr::length(movement) > 1.0f) {
      movement = sr::normalize(movement);
    }
    camera.moveLocal(movement * (2.5f * deltaSeconds));

    if (options.rayTracing) {
      sr::rayTrace(framebuffer, camera, assets.mesh, assets.texturePointers);
    } else {
      renderFrame(framebuffer, camera, assets.mesh, assets.textures);
    }
    window.present(framebuffer);
    ++frame;

    if (options.frames > 0 && frame >= options.frames) {
      break;
    }
  }

  return 0;
}
