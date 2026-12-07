#include "emulator.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <cstring>
#include <array>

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
    std::cerr << "Error reading cartridge header from: " << cart_file_path << '\n';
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
    std::cerr << "Invalid bank count (" << bank_count << ") in cartridge: " << cart_file_path << '\n';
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
      std::cerr << "Error reading cartridge bank " << i << " from: " << cart_file_path << '\n';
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
