#include <charconv>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <system_error>
#include <vector>

#include "render/rasterizer.h"

namespace {

using Clock = std::chrono::steady_clock;

sr::Color solidColor(const sr::RasterFragment&, void* userData) noexcept {
  return *static_cast<const sr::Color*>(userData);
}

bool parsePositive(std::string_view text, int& value) {
  const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
  return error == std::errc{} && end == text.data() + text.size() && value > 0;
}

bool parseArguments(int argc, char** argv, int& triangleCount, int& iterations) {
  for (int i = 1; i < argc; ++i) {
    const std::string_view option(argv[i]);
    if ((option == "--triangles" || option == "--iterations") && i + 1 < argc) {
      int parsed = 0;
      if (!parsePositive(argv[++i], parsed)) return false;
      if (option == "--triangles") triangleCount = parsed;
      else iterations = parsed;
    } else if (option == "--help") {
      std::cout << "Usage: renderer_benchmarks [--triangles count] [--iterations count]\n";
      return false;
    } else {
      return false;
    }
  }
  return true;
}

std::vector<sr::RasterCommand> makeCommands(int count, int width, int height,
                                            sr::Color* color) {
  std::vector<sr::RasterCommand> commands;
  commands.reserve(static_cast<std::size_t>(count));
  for (int i = 0; i < count; ++i) {
    const int x = (i * 97) % width;
    const int y = (i * 53) % height;
    const float size = static_cast<float>(24 + (i % 7) * 8);
    sr::RasterCommand command;
    command.triangle = {{{{static_cast<float>(x), static_cast<float>(y)}, 0.5f},
                         {{static_cast<float>(x) + size, static_cast<float>(y) + size * 0.15f},
                          0.5f},
                         {{static_cast<float>(x) + size * 0.3f,
                           static_cast<float>(y) + size},
                          0.5f}}};
    command.shader = solidColor;
    command.userData = color;
    commands.push_back(command);
  }
  return commands;
}

template <typename Render>
double measure(sr::Framebuffer& framebuffer, const std::vector<sr::RasterCommand>& commands,
               int iterations, Render render) {
  constexpr int warmupFrames = 2;
  for (int i = 0; i < warmupFrames; ++i) {
    framebuffer.clear(sr::rgba(8, 12, 20));
    render(framebuffer, commands);
  }

  const auto start = Clock::now();
  for (int i = 0; i < iterations; ++i) {
    framebuffer.clear(sr::rgba(8, 12, 20));
    render(framebuffer, commands);
  }
  const auto elapsed = std::chrono::duration<double>(Clock::now() - start).count();
  return elapsed / iterations;
}

void printResult(const char* label, double secondsPerFrame, int triangleCount) {
  std::cout << label << ": " << secondsPerFrame * 1000.0 << " ms/frame, "
            << triangleCount / secondsPerFrame << " submitted triangles/s\n";
}

}  // namespace

int main(int argc, char** argv) {
  constexpr int width = 960;
  constexpr int height = 540;
  int triangleCount = 1000;
  int iterations = 10;
  if (!parseArguments(argc, argv, triangleCount, iterations)) {
    return argc > 1 && std::string_view(argv[1]) == "--help" ? EXIT_SUCCESS : EXIT_FAILURE;
  }

  sr::Color color = sr::rgba(70, 180, 240);
  const auto commands = makeCommands(triangleCount, width, height, &color);
  sr::Framebuffer framebuffer(width, height);

  const double serialSeconds = measure(
      framebuffer, commands, iterations,
      [](sr::Framebuffer& target, const auto& batch) {
        for (const auto& command : batch) {
          sr::rasterizeTriangle(target, command.triangle, command.shader, command.userData,
                                command.cullBackFaces);
        }
      });
  const double tiledSeconds = measure(
      framebuffer, commands, iterations,
      [](sr::Framebuffer& target, const auto& batch) {
        sr::rasterizeTrianglesTiled(target, batch);
      });

  std::cout << "Framebuffer: " << width << 'x' << height << ", triangles: " << triangleCount
            << ", measured frames: " << iterations << " (2 warmup frames per mode)\n";
  printResult("Serial", serialSeconds, triangleCount);
  printResult("Tiled", tiledSeconds, triangleCount);
  std::cout << "Tiled speedup: " << serialSeconds / tiledSeconds << "x\n";
  return EXIT_SUCCESS;
}
