#include "emulator.hpp"

void Emu::render() {
  if (!renderer || !disp_texture) {
    return;
  }

  // upload the whole framebuffer to renderer and stretch it over the window
  SDL_UpdateTexture(
    disp_texture.get(), nullptr, disp_buffer.data(), 320 * sizeof(uint32_t));
  SDL_RenderClear(renderer.get());
  SDL_RenderTexture(renderer.get(), disp_texture.get(), nullptr, nullptr);
  SDL_RenderPresent(renderer.get());
}
