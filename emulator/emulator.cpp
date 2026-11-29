#include "emulator.hpp"

#include <cstring>
#include <iostream>
#include <sys/types.h>
#include <vector>
// #include <fstream>
// #include <filesystem>
// #include <string>

void display_flags(std::string argvzero) {
  std::cerr << "Usage: " << argvzero << " <input_file.rom> -flags\n"
            << "Flags: \n"
            << "w\tAllow writing to cartridge during runtime\n"
            << "-s\tSave to cartridge on exit\n";
}

void Emu::emu_return() {
  program_counter = returns.back();
  returns.pop_back();
}

int main(int argc, char *argv[]) {

  // TODO: get args better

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

  /* cartridge loading will have to be changed due to how everything is stored
  being changed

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
    input_file.read(reinterpret_cast<char*>(disc_address), 16384 *
  sizeof(uint16_t));

  }

  { // Loading BIOS
    std::filesystem::path bios_path =
  std::filesystem::path(argv[0]).parent_path() / "bios.bin"; std::ifstream
  bios_file(bios_path, std::ios::binary); if (!bios_file.is_open()) { std::cerr
  << "Could not open BIOS"; return 1;
    }
  }
  */

  while (computer.clock) {
    for (int i = 0; i < 10000 && computer.clock; i++) {
      computer.cycle();
    }
  }
  return 0;
}
