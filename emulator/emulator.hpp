#include <cstdint>
#include <vector>
#include <array>

namespace Op{
enum : uint16_t{
  NOP   = 0b00000,
  JMP   = 0b00001,
  JZ    = 0b00010,
  JC    = 0b00011,
  JL    = 0b00100,
  RET   = 0b00101,
  JLR   = 0b00110,
  JR    = 0b00111,
  MV    = 0b01000,
  SWP   = 0b01001,
  CMP   = 0b01010,
  ST    = 0b01011,
  LD    = 0b01100,
  STR   = 0b01101,
  LDR   = 0b01110,
  CLR   = 0b01111,
  INC   = 0b10000,
  ADD   = 0b10010,
  SUB   = 0b10011,
  AND   = 0b10100,
  OR    = 0b10101,
  XOR   = 0b10110,
  NOT   = 0b10111,
  SHL   = 0b11000,
  SHR   = 0b11001,
  MUL   = 0b11010,
  ADDI  = 0b11011,
  JANZ  = 0b11100,
  JAZ   = 0b11101,
  HLT   = 0b11110,
};
}
namespace Reg{
enum : uint16_t{
  A = 0,
  B = 1,
  C = 2,
  D = 3,
  E = 4,
  F = 5,
  G = 6,
  I = 7
};
}

// I put every var here so that everything doesnt have to be in main() func
struct Emu{
  std::vector<std::array<uint16_t, 16384>> cartridge;
  std::array<std::array<uint16_t, 20480>, 3> display;
  std::array<std::array<uint16_t, 128>, 10> font;
  std::array<uint16_t, 65536> memory;
  std::vector<uint16_t> returns;
  std::array<uint16_t, 8> registers;
  uint16_t program_counter = 2048; // start at this because program starts at 2048
  bool carry = false; // carry flag
  bool clock = true; // decides if the computer is running or not

  void load(uint16_t reg, uint16_t addr);
  void store(uint16_t reg, uint16_t addr);
  void cart_bswitch(uint16_t banknum);
  void disp_bswitch(uint16_t banknum);
  void font_bswitch(uint16_t banknum);
  void jump(uint16_t addr);
  void emu_return();
};
