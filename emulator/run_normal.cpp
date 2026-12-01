#include "emulator.hpp"

void Emu::run_normal(){
while (clock) {
  for (int i = 0; i < 1000000 && clock; ++i) {
    // handle input and audio at 240hz
    // audio is currently not a priority
    // auto start = std::chrono::steady_clock::now();
    // auto duration = std::chrono::duration<double, std::milli>(1000.0 / 240.0);
    // while (clock && (std::chrono::steady_clock::now() - start) < duration) {
      cycle();
    // }
  }
  tick_io();
  tick_audio();
  SDL_RenderPresent(renderer.get());
}
}
