#include "../emulator/emulator.hpp"
#include <SDL3/SDL.h>
#include <cassert>
#include <print>

int main() {
  Emu emu{};
  SDL_Init(SDL_INIT_VIDEO);
  emu.window.reset(SDL_CreateWindow("Test", 320, 192, SDL_WINDOW_HIDDEN));
  // description for these instructions are listed below
  // this is pre file loading for emulator so i am just making a quick test like this
  emu.memory[0x0800] = 0b0111100000000000; // CLR A
  emu.memory[0x0801] = 0b1101100001100100; // ADDI 100
  emu.memory[0x0802] = 0b0100000000000001; // MV A B (set B = A)
  emu.memory[0x0803] = 0b1101111101000001; // ADDI -95 (A should be 5 after this)
  emu.memory[0x0803] = 0b1101111110100001; // ADDI -95 (A should be 5 after this)
  emu.memory[0x0804] = 0b1101000000000001; // MUL A B (A should be 500)
  emu.memory[0x0805] = 0b1111000000000000; // HLT
  std::println("Testing CLR A, ADDI 100, MV A B, ADDI -95, MUL A B");
  while (emu.clock) {
    std::println("program counter: {}", emu.program_counter);
    emu.cycle();
    std::println("registers: {}", emu.registers);
  }

  SDL_Quit();
  return 0;
}
