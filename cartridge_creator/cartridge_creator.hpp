#pragma once

#include <cstdint>
#include <string>
#include <vector>

static constexpr std::size_t BANK_WORDS = 16384;
static constexpr std::size_t BANK_BYTES =
  BANK_WORDS * sizeof(uint16_t); // 32768
static constexpr std::size_t MAX_BANKS = 65536;

struct CartridgeCreator {
  std::vector<std::string> input_paths = {}; // one .bin per bank
  std::string output_path = "output.rom";
  std::string error;

  // i think its self explanatory, this does the cartridge creation stuff
  bool create();
};
