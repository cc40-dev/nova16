#include "emulator.hpp"
#include <chrono>
#include <print>

void Emu::run_debug(){
while (clock) {
  for (int i = 0; i < 4 && clock; ++i) {
    // handle input and audio at 240hz
    // audio is currently not a priority
    tick_io();
    tick_audio();
    auto start = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration<double, std::milli>(1000.0 / 240.0);
    while (clock && (std::chrono::steady_clock::now() - start) < duration) {
      std::println("program counter: {}", program_counter);
      cycle();
      std::println("registers: {}", registers);
    }
  }
  SDL_RenderPresent(renderer.get());
}
}
