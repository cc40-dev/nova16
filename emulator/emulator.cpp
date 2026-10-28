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
    {0b00000, false},  {0b00001, false},
    {0b00010, false},   {0b00011, false},
    {0b00110, true},  {0b00111, true},
    {0b01000, true},   {0b01001, true},
    {0b01010, true},  {0b01011, false},
    {0b01100, false},   {0b01101, true},
    {0b01110, true},  {0b01111, true},
    {0b10000, false},  {0b10010, true},
    {0b10011, true},  {0b10100, true},
    {0b10101, true},   {0b10110, true},
    {0b10111, true},  {0b11000, false},
    {0b11001, false},  {0b11010, true},
    {0b11011, false}, {0b11100, false},
    {0b11101, false},  {0b11110, false}
};

void bank_switch(
  std::array<uint16_t, 65536>& memory,
  std::vector<std::array<uint16_t, 16384>>& cartridge,
  int bank_num
){
  for(int i = 0; i < 16384; i++){
    memory[i + 2048] = cartridge[bank_num][i];
  }
  return;
}

void bank_switch(
  std::array<uint16_t, 65536>& memory,
  std::array<std::array<uint16_t, 20480>, 3>& display,
  int banknum
){
  for(int i = 0; i < 20480; i++){
    memory[i + 45056] = display[banknum][i];
  }
  return;
}

void display_flags(std::string argvzero){
    std::cerr << "Usage: " << argvzero << " -flag <input_file.rom>\n"
              << "Flags: \n"
              << "-r\tRun disc in normal mode (all writing is temporary)\n"
              << "-d\tRun disc in debug mode\n"
              << "-w\tRun disc in permanent write mode\n";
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

  std::vector<std::array<uint16_t, 16384>> cartridge{};
  std::array<std::array<uint16_t, 20480>, 3> display;
  std::array<uint16_t, 65536> memory{};

  std::vector<uint16_t> returns{};

  std::array<uint16_t, 8> registers{};
  uint16_t program_counter = 2048; // start at this because program starts at 2048
  bool carry = false; // carry flag
  bool clock = true; // decides if the computer is running or not

  bank_switch(memory, cartridge, 0); // start at bank 0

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



  while(clock) {
    uint16_t op = memory[program_counter] << 11;
      // both registers and immediate are calculated always, to avoid branching
      uint16_t reg2 = memory[program_counter] & 0b0000000000000111;
      uint16_t reg1 = (memory[program_counter] >> 3) & 0b0000000000000111;
      uint16_t& reg = reg2; // if only 1 reg its reg2 this is just easier to think about

      uint16_t immediate = memory[program_counter] & 0b0000011111111111;
      int16_t signed_immediate = (immediate << 5) >> 5;

      // one of the priorities is to avoid branching when possible
      // as it is generally more performant to do so,
      // as well as do HLE (High Level Emulation) when possible.

      // if anything seems really weird here, this is likely why.
      switch (op) {
        case Op::NOP:
          break;
        case Op::JMP:
          program_counter = immediate;
          break;
        case Op::JZ:
          if(!registers[Reg::A]){
            program_counter = immediate;
          }
          break;
        case Op::JC:
          if(carry){
            program_counter = immediate;
            break;
          }
        case Op::JL:
          returns.push_back(program_counter);
          program_counter = immediate;
          break;
        case Op::RET:
          program_counter = returns.back();
          returns.pop_back();
          break;
        case Op::JLR:
          returns.push_back(program_counter);
          program_counter = registers[reg];
          break;
        case Op::JR:
          program_counter = registers[reg];
          break;
        case Op::MV:
          registers[reg2] = registers[reg1];
          break;
        case Op::SWP:
          // using xor to swap the regs
          registers[reg1] = registers[reg1] ^ registers[reg2];
          registers[reg2] = registers[reg1] ^ registers[reg2];
          registers[reg1] = registers[reg1] ^ registers[reg2];
          break;
        case Op::CMP:
          carry = reg1 > reg2;
          break;
        case Op::ST:
          if(!( // dont write in the following ranges:
            (immediate <= 0x000f) || // input
            (immediate >= 0x0080 && immediate <= 0x0400) || // immediate bios and font
            (immediate >= 0x4800 && immediate <= 0x67ff) // non immediate bios
          )){
            memory[immediate] = registers[Reg::A];
          }
          break;
        case Op::LD:
          registers[Reg::A] = memory[immediate];
          break;
        case Op::STR:
          if(!( // dont write in the following ranges:
            (registers[reg2] <= 0x000f) || // input
            (registers[reg2] >= 0x0080 && registers[reg2] <= 0x0400) || // immediate bios and font
            (registers[reg2] >= 0x4800 && registers[reg2] <= 0x67ff) // non immediate bios
          )){}
          break;
        case Op::LDR:
          break;
        case Op::INC:
          registers[Reg::I] += signed_immediate;
          break;
      }
    }

  std::cout << "Reg A-G, Index:\n";
  for (const auto& reg : registers){
    std::cout << reg << '\n';
  }
  return 0;
}
