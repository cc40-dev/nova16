#include "emulator.hpp"
#include <iostream>

bool Emu::init(const std::string& input_path) {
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

  // TODO: load ROM from input_path and load BIOS binary into memory

  return true;
}
