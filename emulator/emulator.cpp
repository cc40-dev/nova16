#include "emulator.hpp"
#include "SDL3/SDL_render.h"

#include <chrono>
#include <cstring>
#include <iostream>
#include <sys/types.h>
#include <vector>
// #include <fstream>
// #include <filesystem>
// #include <string>

void display_flags(std::string argvzero) {
  std::cerr << "Usage: " << argvzero << " <input_file.rom> -flags\n"
            << "Flags: \n"
            << "-s\tSave to cartridge on exit\n";
}

void Emu::emu_return() {
  program_counter = returns.back();
  returns.pop_back();
}

int main(int argc, char *argv[]) {

  // TODO: get args better

  if (argc != 3 || std::strlen(argv[1]) != 2) {
    display_flags(argv[0]);
    return 1;
  }

  int mode;

  switch (argv[1][1]) {
  case 'r':
    mode = 0;
    break;
  case 'd':
    mode = 1;
    break;
  case 'w':
    mode = 2;
    break;
  default:
    std::cerr << "Invalid flag\n";
    display_flags(argv[0]);
    return 1;
  }

  Emu computer{};
  computer.init(argv[2]);

  while (computer.clock) {
    for (int i = 0; i < 4 && computer.clock; ++i) {
      // handle input and audio at 240hz
      // audio is currently not a priority
      computer.tick_io();
      computer.tick_audio();
      auto start = std::chrono::steady_clock::now();
      auto duration = std::chrono::duration<double, std::milli>(1000.0 / 240.0);
      while (computer.clock && (std::chrono::steady_clock::now() - start) < duration) {
        computer.cycle();
      }
    }
    SDL_RenderPresent(computer.renderer.get());
  }
  return 0;
}
