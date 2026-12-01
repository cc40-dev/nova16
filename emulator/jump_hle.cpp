#include "emulator.hpp"

void Emu::emu_return() {
  program_counter = returns.back();
  returns.pop_back();
}

void Emu::cart_bswitch(uint16_t bank_num){
  for(int i = 0; i < 16384; i++){
    memory[i + 2048] = cartridge[bank_num][i];
  }
  return;
}

//  TODO: FINISH HLE and other jumpy stuff
void Emu::jump(uint16_t addr){
  // temporarily trying no HLE
  program_counter = addr - 1;
  return;
  // early exit if its just a regular jump
  if (!(addr >= 0x4800 && addr <= 0x67ff)){
    program_counter = addr - 1;
    return;
  }

  // switch statement for HLE
  switch(addr) {
    // this is not the real jumptable, but it doesn't matter since no LLE anyways
    case 0x4800: // bswitch
      cart_bswitch(memory[0x0401]);
      break;
    case 0x4801: // bswitch_to
      cart_bswitch(memory[0x0401]);
      jump(memory[0x0402]);
    case 0x4802: // bswitch_dyn
      cart_bswitch(memory[0x0401]);
      jump(memory[memory[0x0402]]);
    case 0x4803: // disp_goto_xy
      memory[0x001b] = memory[0x0401] >> 6;
      registers[Reg::A] = ~(memory[0x0401] * 320 + memory[0x0402]);
  }
}
