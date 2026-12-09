#include "emulator.hpp"
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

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
