#include "platform/window.h"

#include <cstdio>

#include "render/framebuffer.h"

#ifdef SR_WITH_SDL2
#include <SDL2/SDL.h>
#endif

namespace sr::platform {

#ifdef SR_WITH_SDL2
struct Window::Impl {
  SDL_Window* window = nullptr;
  SDL_Renderer* renderer = nullptr;
  SDL_Texture* texture = nullptr;
  bool quit = false;
};
#else
struct Window::Impl {};
#endif

Window::Window() = default;

Window::~Window() { close(); }

bool Window::isSupported() noexcept {
#ifdef SR_WITH_SDL2
  return true;
#else
  return false;
#endif
}

bool Window::isOpen() const noexcept { return impl_ != nullptr; }

bool Window::create(int width, int height, const std::string& title) {
#ifdef SR_WITH_SDL2
  if (impl_ != nullptr) {
    return true;
  }

  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
    return false;
  }

  auto* impl = new Impl();
  impl->window = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  width, height, SDL_WINDOW_SHOWN);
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

  impl_ = impl;
  return true;
#else
  (void)width;
  (void)height;
  (void)title;
  std::fprintf(stderr, "window support is disabled: SDL2 was not found at configure time\n");
  return false;
#endif
}

void Window::present(const Framebuffer& framebuffer) {
#ifdef SR_WITH_SDL2
  if (impl_ == nullptr || impl_->texture == nullptr) {
    return;
  }

  SDL_UpdateTexture(impl_->texture, nullptr, framebuffer.data(),
                    framebuffer.width() * static_cast<int>(sizeof(Color)));
  SDL_RenderClear(impl_->renderer);
  SDL_RenderCopy(impl_->renderer, impl_->texture, nullptr, nullptr);
  SDL_RenderPresent(impl_->renderer);
#else
  (void)framebuffer;
#endif
}

bool Window::shouldClose() {
#ifdef SR_WITH_SDL2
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
#else
  return true;
#endif
}

void Window::close() {
#ifdef SR_WITH_SDL2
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
#endif
}

}  // namespace sr::platform
