#include "emulator.hpp"
#include <iostream>
#include <random>

bool Emu::init() {
  random.seed(std::random_device{}());

  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
    std::cerr << "SDL initialization failed: " << SDL_GetError() << "\n";
    return false;
  }

  window.reset(SDL_CreateWindow("Nova16 Emulator", 320, 192, 0));
  if (!window) {
    std::cerr << "Window creation failed: " << SDL_GetError() << "\n";
    SDL_Quit();
    return false;
  }

  renderer.reset(SDL_CreateRenderer(window.get(), nullptr));
  if (!renderer) {
    std::cerr << "Renderer creation failed: " << SDL_GetError() << "\n";
    SDL_Quit();
    return false;
  }

  disp_texture.reset(SDL_CreateTexture(
    renderer.get(),
    SDL_PIXELFORMAT_RGBA8888,
    SDL_TEXTUREACCESS_STREAMING,
    320,
    192));
  if (!disp_texture) {
    std::cerr << "Texture creation failed: " << SDL_GetError() << "\n";
    SDL_Quit();
    return false;
  }

  return true;
}
