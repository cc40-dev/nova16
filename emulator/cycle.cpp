#include "../opcodes/opcodes.hpp"
#include "emulator.hpp"

void Emu::cycle() {
  uint16_t op = memory[program_counter] >> 11;
  // both registers and immediate are calculated always, to avoid branching
  uint16_t reg2 = memory[program_counter] & 0b0000000000000111;
  uint16_t reg1 = (memory[program_counter] >> 3) & 0b0000000000000111;
  uint16_t& reg =
    reg2; // if only 1 reg its reg2 this is just easier to think about

  uint16_t immediate = memory[program_counter] & 0b0000011111111111;
  // logical shift immediate 5 left to move the sign bit to the top, then
  // arithmetic shift 5 right this sign extends 11 bit to 16 bit
  int16_t signed_immediate = static_cast<int16_t>(immediate << 5) >> 5;

  //  TODO: Add HLE for jumps (intercept bios func jumps)
  //  TODO: Add audio and visual output
  switch (op) {
  case Op::NOP:
    break;
  case Op::JMP:
    jump(program_counter + signed_immediate);
    break;
  case Op::JZ:
    if (!registers[Reg::I]) {
      jump(program_counter + signed_immediate);
    }
    break;
  case Op::JC:
    if (carry) {
      jump(program_counter + signed_immediate);
    }
    break;
  case Op::JL:
    returns.push_back(program_counter);
    jump(program_counter + signed_immediate);
    break;
  case Op::RET:
    emu_return();
    break;
  case Op::JLR:
    returns.push_back(program_counter);
    jump(registers[reg]);
    break;
  case Op::JR:
    jump(registers[reg]);
    break;
  case Op::MV:
    registers[reg2] = registers[reg1];
    break;
  case Op::SWP: {
    uint16_t backup = registers[reg1];
    registers[reg1] = registers[reg2];
    registers[reg2] = backup;
  } break;
  case Op::CMP:
    carry = static_cast<int16_t>(registers[reg1]) <
            static_cast<int16_t>(registers[reg2]);
    break;
  case Op::ST:
    store(registers[Reg::A], immediate);
    break;
  case Op::LD:
    load(registers[Reg::A], immediate);
    break;
  case Op::STR:
    store(registers[reg1], registers[reg2]);
    break;
  case Op::LDR:
    load(registers[reg1], registers[reg2]);
    break;
  case Op::CLR:
    registers[reg] = 0;
    break;
  case Op::INC:
    registers[Reg::I] += signed_immediate;
    break;
  case Op::ADD:
    __builtin_add_overflow(
      registers[reg1], registers[reg2], &registers[Reg::A]);
    break;
  case Op::SUB:
    __builtin_sub_overflow(
      registers[reg1], registers[reg2], &registers[Reg::A]);
    break;
  case Op::AND:
    registers[Reg::A] = registers[reg1] & registers[reg2];
    break;
  case Op::OR:
    registers[Reg::A] = registers[reg1] | registers[reg2];
    break;
  case Op::XOR:
    registers[Reg::A] = registers[reg1] ^ registers[reg2];
    break;
  case Op::NOT:
    registers[Reg::A] = ~registers[reg];
    break;
  case Op::SHL:
    if (immediate <= 16) [[likely]] {
      // use [[likely]] so that theres not too much lag from branching
      // its most likely the machine code being ran is using shifts for actual
      // shifting
      registers[Reg::A] <<= immediate;
    } else {
      registers[Reg::A] = 0;
    }
    break;
  case Op::SHR:
    if (immediate <= 16) [[likely]] {
      registers[Reg::A] >>= immediate;
    } else {
      registers[Reg::A] = 0;
    }
    break;
  case Op::MUL:
    __builtin_mul_overflow(
      registers[reg1], registers[reg2], &registers[Reg::A]);
    break;
  case Op::ADDI:
    __builtin_add_overflow(
      registers[Reg::A], signed_immediate, &registers[Reg::A]);
    break;
  case Op::JANZ:
    if (registers[Reg::A]) {
      jump(program_counter + signed_immediate);
    }
    break;
  case Op::JAZ:
    if (!registers[Reg::A]) {
      jump(program_counter + signed_immediate);
    }
    break;
  case Op::HLT:
    clock = false;
    break;
  default:
    break;
  }
  ++program_counter;
}
