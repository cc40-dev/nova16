#include "emulator.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

bool Emu::load_bios() {
  const char* base_path = SDL_GetBasePath();
  if (!base_path) {
    std::cerr << "Could not determine executable directory: " << SDL_GetError()
              << '\n';
    return false;
  }

  const std::string bios_path = std::string(base_path) + "bios.bin";

  std::ifstream file(bios_path, std::ios::binary | std::ios::ate);
  if (!file.is_open()) {
    std::cerr << "Could not open BIOS file: " << bios_path << '\n';
    return false;
  }

  const std::streamsize size = file.tellg();
  if (size <= 0 || size % static_cast<std::streamsize>(sizeof(uint16_t)) != 0) {
    std::cerr << "Invalid BIOS size in: " << bios_path << '\n';
    return false;
  }

  const std::size_t words = static_cast<std::size_t>(size) / sizeof(uint16_t);

  constexpr std::size_t BIOS_START = MemPositions::ReciprocalTable;
  constexpr std::size_t BIOS_END = MemPositions::Cartridge;
  if (words > BIOS_END - BIOS_START) {
    std::cerr << "BIOS is too large (" << words << " words) for: " << bios_path
              << '\n';
    return false;
  }

  std::vector<uint16_t> bios(words);
  file.seekg(0);
  file.read(reinterpret_cast<char*>(bios.data()), size);
  if (file.gcount() != size) {
    std::cerr << "Error reading BIOS from: " << bios_path << '\n';
    return false;
  }

  std::copy_n(bios.begin(), words, memory.begin() + BIOS_START);

  return true;
}
