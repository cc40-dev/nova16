#include "emulator.hpp"

#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <cstdint>

int main(int argc, char *argv[]) {

  if (argc != 3 || std::strlen(argv[1]) != 2) {
    std::cerr << "Usage: " << argv[0] << " -flag <input_file.novadisc>\n"
              << "Flags: \n"
              << "-r\tRun disc in normal mode\n"
              << "-d\tRun disc in debug mode\n"
              << "-w\tRun disc in write mode\n";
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
    std::cerr << "Invalid flag\n"
              << "Flags: \n"
              << "-r\tRun disc in normal mode\n"
              << "-d\tRun disc in debug mode\n"
              << "-w\tRun disc in write mode\n";
    return 1;
  }

  uint16_t memory[65535]{};
  uint16_t registers[7]{};
  uint16_t program_counter = 2048; // bootstraps to 2048
  bool carry = false;
  bool clock = true;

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

    uint16_t* disc_area = &memory[2048];
    input_file.read(reinterpret_cast<char*>(disc_area), 16384 * sizeof(uint16_t));
  }

  while(clock) {}
  return 0;
}
