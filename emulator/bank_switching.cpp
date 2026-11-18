#include "emulator.hpp"

void Emu::cart_bswitch(uint16_t bank_num){
  for(int i = 0; i < 16384; i++){
    memory[i + 2048] = cartridge[bank_num][i];
  }
  return;
}

void Emu::disp_bswitch(uint16_t banknum){
  for(int i = 0; i < 20480; i++){
    memory[i + 45056] = display[banknum][i];
  }
  return;
}

void Emu::font_bswitch(uint16_t banknum){
  for(int i = 0; i < 128; i++){
    memory[i + 0x381] = font[banknum][i];
  }
}
