#include "emulator.hpp"

// TODO: FINISH ST and LD
void Emu::load(uint16_t reg, uint16_t addr){
  return;
}

void Emu::store(uint16_t reg, uint16_t addr){
  // early exit for input
  if (addr <= 0x000f) {
    return;
  }
  // early exit for immediate bios and font
  if (0x0080 <= addr && addr <= 0x0400){
    return;
  }
  // early exit for non immediate bios
  if (0x04800 <= addr && addr <= 0x67ff){
    return;
  }
  memory[addr] = reg;

}
