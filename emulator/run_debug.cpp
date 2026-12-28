#include "emulator.hpp"
#include <chrono>
#include <iostream>
#include <print>
#include <thread>

bool Emu::run_debug() {
  using steady = std::chrono::steady_clock;

  AudioCore audio_core_struct(*this);
  if (!audio_core_struct.init()) {
    std::cerr << "Could not initialize audio";
    return false;
  }

  std::jthread audio_thread([&] { audio_core_struct.run(); });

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
    // four 240 Hz ticks make one 60 Hz frame
    render();
  }
  return true;
}
