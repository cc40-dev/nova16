#include "emulator.hpp"
#include <algorithm>
#include <cstdint>

void Emu::emu_return() {
  program_counter = returns.back();
  returns.pop_back();
}

void Emu::cart_bswitch(uint16_t bank_num) {
  if (bank_num >= cartridge.size()) {
    // invalid bank, fail silently like the firmware functions
    return;
  }

  const uint16_t current_bank = memory[MemPositions::CartBswitch];
  if (current_bank == bank_num) {
    return;
  }

  // save the cartridge data back into whichever bank is loaded
  if (current_bank < cartridge.size()) {
    std::copy_n(
      memory.begin() + MemPositions::Cartridge,
      CART_SIZE,
      cartridge[current_bank].begin());
  }

  // load the new bank into memory and remember which one is loaded
  std::copy_n(
    cartridge[bank_num].begin(),
    CART_SIZE,
    memory.begin() + MemPositions::Cartridge);
  memory[MemPositions::CartBswitch] = bank_num;
}

void Emu::font_bswitch(uint16_t banknum) {
  if (banknum >= 10) {
    return; // early exit on invalid
  }
  // font is read only, so only loading is necessary
  std::copy_n(
    font[banknum].begin(), 128, memory.begin() + MemPositions::FontTable);
}

//  TODO: FINISH HLE and other jumpy stuff
void Emu::jump(uint16_t addr) {
  // early exit if its just a regular jump
  if (!(addr >= 0x4800 && addr <= 0x67ff)) {
    program_counter = addr;
    return;
  }

  // switch statement for HLE

  switch (addr) {
  // this is not the real assembly according jumptable, but it doesn't matter
  // since no LLE firmware yet anyways.
  case 0x4800:
    Firmware::bswitch(*this);
    emu_return();
    break;
  case 0x4803: // bswitch_to
    Firmware::bswitch_to(*this);
    break;
  case 0x4806:
    Firmware::bswitch_dyn(*this);
    break;
  case 0x4809:
    Firmware::disp_goto_xy(*this);
    emu_return();
    break;
  case 0x480c:
    Firmware::fill_disp(*this);
    emu_return();
    break;
  case 0x480f:
    Firmware::render_pixel(*this);
    emu_return();
    break;
  case 0x4812:
    Firmware::render_hori_line(*this);
    emu_return();
    break;
  case 0x4815:
    Firmware::render_hori_given_addr(*this);
    emu_return();
    break;
  case 0x4818:
    Firmware::render_line(*this);
    emu_return();
    break;
  case 0x481b:
    Firmware::render_tri(*this);
    emu_return();
    break;
  case 0x481e:
    Firmware::render_rect(*this);
    emu_return();
    break;
  case 0x4821:
    Firmware::render_circle(*this);
    emu_return();
    break;
  case 0x4824:
    Firmware::render_sprite(*this);
    emu_return();
    break;
  case 0x4827:
    Firmware::print_char(*this);
    emu_return();
    break;
  case 0x482a:
    Firmware::print_str(*this);
    emu_return();
    break;
  case 0x482d:
    Firmware::print_fancy(*this);
    emu_return();
    break;
  case 0x4830:
    Firmware::int_to_str(*this);
    emu_return();
    break;
  case 0x4833:
    Firmware::hex_to_str(*this);
    emu_return();
    break;
  case 0x4836:
    Firmware::point3d_to_point2d(*this);
    emu_return();
    break;
  case 0x4839:
    Firmware::point3d_rot(*this);
    emu_return();
    break;
  case 0x483c:
    Firmware::div_mod(*this);
    emu_return();
    break;
  case 0x483f:
    Firmware::sin_fancy(*this);
    emu_return();
    break;
  case 0x4842:
    Firmware::cos_fancy(*this);
    emu_return();
    break;
  case 0x4845:
    Firmware::tan_fancy(*this);
    emu_return();
    break;
  case 0x4848:
    Firmware::asin(*this);
    emu_return();
    break;
  case 0x484b:
    Firmware::acos(*this);
    emu_return();
    break;
  case 0x484e:
    Firmware::atan(*this);
    emu_return();
    break;
  case 0x4851:
    Firmware::mem_copy(*this);
    emu_return();
    break;
  case 0x4854:
    Firmware::mem_fill(*this);
    emu_return();
    break;
  default:
    program_counter = addr;
    return;
  }
}
