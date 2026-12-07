#include "emulator.hpp"
#include <chrono>

void Emu::run_normal() {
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
          cycle();
        }
      }
    }
    // four 240 Hz ticks make one 60 Hz frame
    render();
  }
}
