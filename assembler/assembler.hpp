#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct OperatorInfo{
  uint16_t opcode;
  int immediate_count;
  int reg_count;
};

struct LineData {
  std::string line;
  std::vector<std::string> tokens;
  bool is_label;
  std::string label_name;
};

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
