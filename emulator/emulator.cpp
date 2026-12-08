#include "emulator.hpp"

#include <cstring>
#include <iostream>
#include <sys/types.h>
// #include <fstream>
// #include <filesystem>
// #include <string>

void display_flags(std::string argvzero) {
  std::cerr << "Usage: " << argvzero << " <input_file.rom> -flags\n"
            << "Flags: \n"
            << "-r\tRun cartridge\n"
            << "-d\tRun cartridge debug\n";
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
  if (!computer.init()) {
    return 1;
  }

  if (!computer.load_cart(argv[2])) {
    return 1;
  }

  switch(mode){
    case 0:
      computer.run_normal();
      break;
    case 1:
      computer.run_debug();
      break;
  }

  return 0;
}
