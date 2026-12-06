#include "platform/window.h"

#include <cstdio>

#include "render/framebuffer.h"
#include <SDL2/SDL.h>

namespace sr::platform {

struct Window::Impl {
  SDL_Window* window = nullptr;
  SDL_Renderer* renderer = nullptr;
  SDL_Texture* texture = nullptr;
  int textureWidth = 0;
  int textureHeight = 0;
  bool quit = false;
};

Window::Window() = default;

Window::~Window() { close(); }

bool Window::isOpen() const noexcept { return impl_ != nullptr; }

bool Window::create(int width, int height, const std::string& title) {
  if (impl_ != nullptr) {
    return true;
  }

  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
    return false;
  }

  auto* impl = new Impl();
  impl->window = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  width, height, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
  if (impl->window == nullptr) {
    std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
    SDL_Quit();
    delete impl;
    return false;
  }

  impl->renderer = SDL_CreateRenderer(
      impl->window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (impl->renderer == nullptr) {
    impl->renderer = SDL_CreateRenderer(impl->window, -1, SDL_RENDERER_SOFTWARE);
  }
  if (impl->renderer == nullptr) {
    std::fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
    SDL_DestroyWindow(impl->window);
    SDL_Quit();
    delete impl;
    return false;
  }

  impl->texture =
      SDL_CreateTexture(impl->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
                        width, height);
  if (impl->texture == nullptr) {
    std::fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
    SDL_DestroyRenderer(impl->renderer);
    SDL_DestroyWindow(impl->window);
    SDL_Quit();
    delete impl;
    return false;
  }
  impl->textureWidth = width;
  impl->textureHeight = height;

  impl_ = impl;
  return true;
}

void Window::present(const Framebuffer& framebuffer) {
  if (impl_ == nullptr || impl_->renderer == nullptr) {
    return;
  }

  if (framebuffer.width() != impl_->textureWidth || framebuffer.height() != impl_->textureHeight) {
    SDL_Texture* resizedTexture =
        SDL_CreateTexture(impl_->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
                          framebuffer.width(), framebuffer.height());
    if (resizedTexture == nullptr) {
      std::fprintf(stderr, "SDL_CreateTexture failed after resize: %s\n", SDL_GetError());
      return;
    }
    SDL_DestroyTexture(impl_->texture);
    impl_->texture = resizedTexture;
    impl_->textureWidth = framebuffer.width();
    impl_->textureHeight = framebuffer.height();
  }

  SDL_UpdateTexture(impl_->texture, nullptr, framebuffer.data(),
                    framebuffer.width() * static_cast<int>(sizeof(Color)));
  SDL_RenderClear(impl_->renderer);
  SDL_RenderCopy(impl_->renderer, impl_->texture, nullptr, nullptr);
  SDL_RenderPresent(impl_->renderer);
}

WindowSize Window::size() const noexcept {
  if (impl_ == nullptr || impl_->window == nullptr) {
    return {};
  }

  WindowSize result;
  SDL_GetWindowSize(impl_->window, &result.width, &result.height);
  return result;
}

bool Window::shouldClose() {
  if (impl_ == nullptr) {
    return true;
  }

  SDL_Event event;
  while (SDL_PollEvent(&event) != 0) {
    if (event.type == SDL_QUIT) {
      impl_->quit = true;
    } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
      impl_->quit = true;
    }
  }
  return impl_->quit;
}

CameraInput Window::cameraInput() const noexcept {
  if (impl_ == nullptr) {
    return {};
  }

  const Uint8* keys = SDL_GetKeyboardState(nullptr);
  if (keys == nullptr) {
    return {};
  }
  return {static_cast<float>(keys[SDL_SCANCODE_D]) - static_cast<float>(keys[SDL_SCANCODE_A]),
          static_cast<float>(keys[SDL_SCANCODE_E]) - static_cast<float>(keys[SDL_SCANCODE_Q]),
          static_cast<float>(keys[SDL_SCANCODE_W]) - static_cast<float>(keys[SDL_SCANCODE_S])};
}

void Window::close() {
  if (impl_ == nullptr) {
    return;
  }

  if (impl_->texture != nullptr) {
    SDL_DestroyTexture(impl_->texture);
  }
  if (impl_->renderer != nullptr) {
    SDL_DestroyRenderer(impl_->renderer);
  }
  if (impl_->window != nullptr) {
    SDL_DestroyWindow(impl_->window);
  }
  delete impl_;
  impl_ = nullptr;
  SDL_Quit();
}

}  // namespace sr::platform
