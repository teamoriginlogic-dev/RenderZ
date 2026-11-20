#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>

#include "core/math.h"
#include "platform/window.h"
#include "render/framebuffer.h"

namespace {

struct Options {
  int width = 960;
  int height = 540;
  int frames = 0;
  std::string output = "frame.ppm";
  bool headless = false;
  bool showHelp = false;
};

void printUsage(const char* program) {
  std::printf(
      "usage: %s [options]\n"
      "\n"
      "  --width <pixels>   framebuffer width (default 960)\n"
      "  --height <pixels>  framebuffer height (default 540)\n"
      "  --frames <count>   stop after N frames, 0 runs until closed (default 0)\n"
      "  --headless         render without a window and write a PPM image\n"
      "  --output <path>    PPM output path used by --headless (default frame.ppm)\n"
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

    if (arg == "--headless") {
      options.headless = true;
      continue;
    }

    if (i + 1 >= argc) {
      std::fprintf(stderr, "error: %s requires a value\n", argv[i]);
      return false;
    }
    const char* value = argv[++i];

    if (arg == "--width") {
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
      if (!parseInteger(value, 1, options.frames)) {
        std::fprintf(stderr, "error: invalid frame count '%s'\n", value);
        return false;
      }
    } else if (arg == "--output") {
      options.output = value;
    } else {
      std::fprintf(stderr, "error: unknown option '%s'\n", arg.data());
      return false;
    }
  }

  return true;
}

sr::Color toColor(sr::Vec3 rgb) {
  const auto channel = [](float value) {
    const float clamped = std::clamp(value, 0.0f, 1.0f);
    return static_cast<std::uint8_t>(clamped * 255.0f + 0.5f);
  };
  return sr::rgba(channel(rgb.x), channel(rgb.y), channel(rgb.z));
}

// Placeholder scene: an animated vertical gradient. Replace this with actual
// geometry submission once a rasterizer exists.
void renderFrame(sr::Framebuffer& framebuffer, int frame) {
  const float shift = 0.5f + 0.5f * std::sin(static_cast<float>(frame) * 0.05f);
  const sr::Vec3 top =
      sr::lerp(sr::Vec3(0.05f, 0.10f, 0.25f), sr::Vec3(0.25f, 0.05f, 0.30f), shift);
  const sr::Vec3 bottom =
      sr::lerp(sr::Vec3(0.90f, 0.55f, 0.20f), sr::Vec3(0.20f, 0.60f, 0.75f), shift);

  const int width = framebuffer.width();
  const int height = framebuffer.height();
  const float invWidth = width > 1 ? 1.0f / static_cast<float>(width - 1) : 0.0f;
  const float invHeight = height > 1 ? 1.0f / static_cast<float>(height - 1) : 0.0f;

  for (int y = 0; y < height; ++y) {
    const sr::Vec3 row = sr::lerp(top, bottom, static_cast<float>(y) * invHeight);
    for (int x = 0; x < width; ++x) {
      const float horizontal = 0.85f + 0.15f * (static_cast<float>(x) * invWidth);
      framebuffer.setPixel(x, y, toColor(row * horizontal));
    }
  }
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

  sr::Framebuffer framebuffer(options.width, options.height);
  sr::platform::Window window;

  bool headless = options.headless;
  if (!headless && !window.create(options.width, options.height, "software-renderer")) {
    std::fprintf(stderr, "window unavailable, rendering headless instead\n");
    headless = true;
  }

  // In headless mode, default to a single frame so the command terminates.
  const int frameLimit = options.frames > 0 ? options.frames : (headless ? 1 : 0);

  int frame = 0;
  while (true) {
    renderFrame(framebuffer, frame);
    ++frame;

    if (!headless) {
      window.present(framebuffer);
      if (window.shouldClose()) {
        break;
      }
    }

    if (frameLimit > 0 && frame >= frameLimit) {
      break;
    }
  }

  if (headless) {
    if (!framebuffer.savePPM(options.output)) {
      std::fprintf(stderr, "error: could not write '%s'\n", options.output.c_str());
      return 1;
    }
    std::printf("wrote %s (%dx%d)\n", options.output.c_str(), options.width, options.height);
  }

  return 0;
}
