#include "emulator.hpp"
#include <algorithm>
#include <cstring>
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

bool Emu::load_cart(std::string cart_file_path) {
  std::ifstream file(cart_file_path, std::ios::binary);
  if (!file.is_open()) {
    std::cerr << "Could not open cartridge file: " << cart_file_path << '\n';
    return false;
  }

  // Read 64-byte header
  std::array<uint8_t, 64> header{};
  file.read(reinterpret_cast<char*>(header.data()), header.size());
  if (file.gcount() != static_cast<std::streamsize>(header.size())) {
    std::cerr << "Error reading cartridge header from: " << cart_file_path
              << '\n';
    return false;
  }

  // Verify tag "NOVA16_CART"
  const std::string tag = "NOVA16_CART";
  std::string file_tag(reinterpret_cast<char*>(header.data()), tag.size());
  if (file_tag != tag) {
    std::cerr << "Invalid cartridge tag in: " << cart_file_path << '\n';
    return false;
  }

  // Read bank count (32-bit uint at offset 16)
  uint32_t bank_count = 0;
  std::memcpy(&bank_count, header.data() + 16, sizeof(bank_count));

  if (bank_count == 0 || bank_count > 65536) {
    std::cerr << "Invalid bank count (" << bank_count
              << ") in cartridge: " << cart_file_path << '\n';
    return false;
  }

  // Resize cartridge vector
  cartridge.resize(bank_count);

  constexpr std::size_t BANK_WORDS = 16384;
  constexpr std::size_t BANK_BYTES = BANK_WORDS * sizeof(uint16_t);

  // Read each bank
  for (uint32_t i = 0; i < bank_count; ++i) {
    file.read(reinterpret_cast<char*>(cartridge[i].data()), BANK_BYTES);
    if (file.gcount() != static_cast<std::streamsize>(BANK_BYTES)) {
      std::cerr << "Error reading cartridge bank " << i
                << " from: " << cart_file_path << '\n';
      return false;
    }
  }

  // Load bank 0 into memory at address 0x0800 (2048).
  // Do not use cart_bswitch here: at startup memory[CartBswitch] is 0, so it
  // would save the empty memory over bank 0 before loading it back, wiping the
  // cartridge we just read.
  std::copy_n(
    cartridge[0].begin(), CART_SIZE, memory.begin() + MemPositions::Cartridge);
  memory[MemPositions::CartBswitch] = 0;

  return true;
}

bool Emu::load_font() {
  const char* base_path = SDL_GetBasePath();
  if (!base_path) {
    std::cerr << "Could not determine executable directory: " << SDL_GetError()
              << '\n';
    return false;
  }

  const std::string font_path = std::string(base_path) + "fonts.bin";

  std::ifstream file(font_path, std::ios::binary | std::ios::ate);
  if (!file.is_open()) {
    std::cerr << "Could not open font file: " << font_path << '\n';
    return false;
  }

  const std::streamsize size = file.tellg();
  if (size <= 0 || size % static_cast<std::streamsize>(sizeof(uint16_t)) != 0) {
    std::cerr << "Invalid font size in: " << font_path << '\n';
    return false;
  }

  constexpr std::size_t BANK_WORDS = 128;
  const std::size_t words = static_cast<std::size_t>(size) / sizeof(uint16_t);
  if (words > font.size() * BANK_WORDS) {
    std::cerr << "Font is too large (" << words << " words) for: " << font_path
              << '\n';
    return false;
  }

  // font_gen.py writes native little-endian words, matching the way the
  // generated file is read back into uint16_t here.
  std::vector<uint16_t> data(words);
  file.seekg(0);
  file.read(reinterpret_cast<char*>(data.data()), size);
  if (file.gcount() != size) {
    std::cerr << "Error reading font from: " << font_path << '\n';
    return false;
  }

  for (std::size_t i = 0; i < words; ++i) {
    font[i / BANK_WORDS][i % BANK_WORDS] = data[i];
  }

  // make bank 0 usable immediately instead of waiting for a bank switch
  font_bswitch(0);

  return true;
}
