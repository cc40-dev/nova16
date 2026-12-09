#include "emulator.hpp"
#include <iostream>
#include <random>

bool Emu::init() {
  random.seed(std::random_device{}());

  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
    std::cerr << "SDL initialization failed: " << SDL_GetError() << "\n";
    return false;
  }

  if (!load_bios()) {
    SDL_Quit();
    return false;
  }

  if (!load_font()) {
    SDL_Quit();
    return false;
  }

  // start at 3x so the 320x192 framebuffer is readable, but let the user
  // resize freely; the renderer keeps the aspect ratio and integer scales.
  window.reset(
    SDL_CreateWindow("Nova16 Emulator", 960, 576, SDL_WINDOW_RESIZABLE));
  if (!window) {
    std::cerr << "Window creation failed: " << SDL_GetError() << "\n";
    SDL_Quit();
    return false;
  }
  SDL_SetWindowMinimumSize(window.get(), 320, 192);

  renderer.reset(SDL_CreateRenderer(window.get(), nullptr));
  if (!renderer) {
    std::cerr << "Renderer creation failed: " << SDL_GetError() << "\n";
    SDL_Quit();
    return false;
  }

  // integer scaling
  if (!SDL_SetRenderLogicalPresentation(
        renderer.get(), 320, 192, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE)) {
    std::cerr << "Logical presentation setup failed: " << SDL_GetError()
              << "\n";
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

  // keep pixel art crisp when the framebuffer is scaled up
  SDL_SetTextureScaleMode(disp_texture.get(), SDL_SCALEMODE_NEAREST);

  return true;
}
