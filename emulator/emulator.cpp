#include "emulator.hpp"

#include <cstring>
// #include <fstream>
#include <iostream>
// #include <string>
#include <cstdint>
// #include <filesystem>
#include <sys/types.h>
#include <vector>
#include <array>
#include <unordered_map>

std::unordered_map<uint16_t, bool> op_imm_or_reg { // false is imm, true is reg
    {0b00000, false},   {0b00001, false},
    {0b00010, false},   {0b00011, false},
    {0b00110, true},    {0b00111, true},
    {0b01000, true},    {0b01001, true},
    {0b01010, true},    {0b01011, false},
    {0b01100, false},   {0b01101, true},
    {0b01110, true},    {0b01111, true},
    {0b10000, false},   {0b10010, true},
    {0b10011, true},    {0b10100, true},
    {0b10101, true},    {0b10110, true},
    {0b10111, true},    {0b11000, false},
    {0b11001, false},   {0b11010, true},
    {0b11011, false},   {0b11100, false},
    {0b11101, false},   {0b11110, false}
};


void display_flags(std::string argvzero){
    std::cerr << "Usage: " << argvzero << " -flag <input_file.rom>\n"
              << "Flags: \n"
              << "-r\tRun disc in normal mode (all writing is temporary)\n"
              << "-d\tRun disc in debug mode\n"
              << "-w\tRun disc in permanent write mode\n";
}

// the next functions until main func are mainly just meant for mutating
// things that are IN main func, or get things from main by ref and doing a
// thing related to it.

void load(){}

void store(){}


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

int main(int argc, char *argv[]) {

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


  /* cartridge loading will have to be changed due to how everything is stored being changed

  { // Loading disc
    std::string input_path = argv[2];
    if (input_path.length() < 9 ||
        input_path.substr(input_path.length() - 9) != ".novadisc") {
      std::cerr << "Input file must have .novadisc extension" << std::endl;
      return 1;
    }

    std::ifstream input_file(input_path, std::ios::binary);

    if (!input_file.is_open()) {
      std::cerr << "Could not open input file: " << input_path << std::endl;
      return 1;
    }

    uint16_t* disc_address = &memory[2048];
    input_file.read(reinterpret_cast<char*>(disc_address), 16384 * sizeof(uint16_t));

  }
  
  { // Loading BIOS
    std::filesystem::path bios_path = std::filesystem::path(argv[0]).parent_path() / "bios.bin";
    std::ifstream bios_file(bios_path, std::ios::binary);
    if (!bios_file.is_open()) {
      std::cerr << "Could not open BIOS";
      return 1;
    }
  }
  */



  while(computer.clock) {
    uint16_t op = computer.memory[computer.program_counter] << 11;
      // both registers and immediate are calculated always, to avoid branching
      uint16_t reg2 = computer.memory[computer.program_counter] & 0b0000000000000111;
      uint16_t reg1 = (computer.memory[computer.program_counter] >> 3) & 0b0000000000000111;
      uint16_t& reg = reg2; // if only 1 reg its reg2 this is just easier to think about

      uint16_t immediate = computer.memory[computer.program_counter] & 0b0000011111111111;
      int16_t signed_immediate = (immediate << 5) >> 5;

      //  TODO: Add HLE for jumps (intercept bios func jumps)
      //  TODO: Add full proper carry flag support
      //  TODO: Add audio and visual output
      //  TODO: Add support for general HLE things
      switch (op) {
        // no NOP case because its the same as default
        case Op::JMP:
          computer.jump(computer.program_counter + signed_immediate);
          break;
        case Op::JZ:
          if(!computer.registers[Reg::I]){
            computer.jump(computer.program_counter + signed_immediate);
          }
          break;
        case Op::JC:
          if(computer.carry){
            computer.jump(computer.program_counter + signed_immediate);
            break;
          }
        case Op::JL:
          computer.returns.push_back(computer.program_counter - 1);
          computer.jump(immediate);
          break;
        case Op::RET:
          computer.emu_return();
          break;
        case Op::JLR:
          computer.returns.push_back(computer.program_counter - 1);
          computer.jump(computer.registers[reg]);
          break;
        case Op::JR:
          computer.jump(computer.registers[reg]);
          break;
        case Op::MV:
          computer.registers[reg2] = computer.registers[reg1];
          break;
        case Op::SWP:
          // using xor to swap the regs
          computer.registers[reg1] = computer.registers[reg1] ^ computer.registers[reg2];
          computer.registers[reg2] = computer.registers[reg1] ^ computer.registers[reg2];
          computer.registers[reg1] = computer.registers[reg1] ^ computer.registers[reg2];
          break;
        case Op::CMP:
          computer.carry = computer.registers[reg1] < computer.registers[reg2];
          break;
        case Op::ST:
          computer.store(computer.registers[Reg::A], immediate);
          break;
        case Op::LD:
          computer.load(computer.registers[Reg::A], immediate);
          break;
        case Op::STR:
          computer.store(computer.registers[reg1], computer.registers[reg1]);
          break;
        case Op::LDR:
          computer.load(computer.registers[reg1], computer.registers[reg1]);
          break;
        case Op::INC:
          computer.registers[Reg::I] += signed_immediate;
          break;
        case Op::ADD:
          __builtin_add_overflow(
            computer.registers[reg1],
            computer.registers[reg2],
            &computer.registers[Reg::A]
          );
          break;
        case Op::SUB:
          __builtin_sub_overflow(
            computer.registers[reg1],
            computer.registers[reg2],
            &computer.registers[Reg::A]
          );
          break;
        case Op::AND:
          computer.registers[Reg::A] = computer.registers[reg1] & computer.registers[reg2];
          break;
        case Op::OR:
          computer.registers[Reg::A] = computer.registers[reg1] | computer.registers[reg2];
          break;
        case Op::XOR:
          computer.registers[Reg::A] = computer.registers[reg1] ^ computer.registers[reg2];
          break;
        case Op::NOT:
          computer.registers[Reg::A] = computer.registers[reg];
          break;
        case Op::SHL:
          computer.registers[Reg::A] <<= signed_immediate;
          break;
        case Op::SHR:
          computer.registers[Reg::A] >>= signed_immediate;
          break;
        case Op::MUL:
          __builtin_mul_overflow(
            computer.registers[reg1],
            computer.registers[reg2],
            &computer.registers[Reg::A]
          );
          break;
        case Op::ADDI:
          __builtin_add_overflow(
            computer.registers[Reg::A],
            signed_immediate,
            &computer.registers[Reg::A]
          );
          break;
        case Op::JANZ:
          if(computer.registers[Reg::A]){
            computer.jump(computer.program_counter + signed_immediate);
          }
          break;
        case Op::JAZ:
          if(!computer.registers[Reg::A]){
            computer.jump(computer.program_counter + signed_immediate);
          }
          break;
        case Op::HLT:
          computer.clock = false;
          break;
        default:
          break;
      }
    }

  return 0;
}
