#include "emulator.hpp"
#include <chrono>
#include <print>

// TODO:
// follow these instructions:
// cycle should be running as FAST as possible. do not do something that will
// slow cycling. it should cycle as much as possible. each cycle is about 2
// nanoseconds, so even "negligible" things are NOT negligible here. it should
// record how fast it is doing cycles every once in a while, and then loop to do
// 1/240th of a seconds worth of cycles before audio and io ticks.
//
// do NOT sacrifice clock speed.
void Emu::run_debug() {
  using steady = std::chrono::steady_clock;
  while (clock) {
    for (int i = 0; i < 4 && clock; i++) {
      tick_io();
      tick_audio();
      const auto start = steady::now();
      constexpr auto time_tick = std::chrono::duration_cast<steady::duration>(
          std::chrono::duration<double>(1.0 / 240.0));

      while (clock && steady::now() - start < time_tick) {
        for (int i = 0; i < 10000 && clock; i++) {
          std::println("program counter: {}", program_counter);
          cycle();
          std::println("registers: {}", registers);
        }
      }
    }
  }
  SDL_RenderPresent(renderer.get());
}
