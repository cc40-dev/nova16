#include "cartridge_creator.hpp"

#include <cstring>
#include <fstream>

bool CartridgeCreator::create() {
  const std::string tag = "NOVA16_CART";

  if (input_paths.empty()) {
    error = "No input files given";
    return false;
  }
  if (input_paths.size() > MAX_BANKS) {
    error = "Max amount of banks in cartridge is " + std::to_string(MAX_BANKS);
    return false;
  }

  std::vector<std::array<uint16_t, BANK_WORDS>> banks{};

  for (const auto& path : input_paths) {
    std::ifstream input_file(path, std::ios::binary);
    if (!input_file.is_open()) {
      error = "Could not open input file: " + path;
      return false;
    }

    input_file.seekg(0, std::ios::end);
    const std::streamoff size = input_file.tellg();
    input_file.seekg(0, std::ios::beg);

    if (size < 0 || static_cast<std::size_t>(size) > BANK_BYTES) {
      error = "Input file too large (" + std::to_string(size) + " bytes, max " +
              std::to_string(BANK_BYTES) + "): " + path;
      return false;
    }

    // fill bank with data as far as possible
    // the rest should be zeroes
    auto& bank = banks.emplace_back();
    input_file.read(reinterpret_cast<char*>(bank.data()), size);
    if (input_file.gcount() != size) {
      error = "Error reading input file: " + path;
      return false;
    }
  }

  std::ofstream out(output_path, std::ios::binary | std::ios::trunc);
  if (!out.is_open()) {
    error = "Could not open output file: " + output_path;
    return false;
  }

  // 64 byte header
  std::array<uint8_t, 64> header{};
  // bytes 0 to 15 do tag and padding
  std::memcpy(header.data(), tag.data(), tag.size());
  // bytes 16 to 19 count the amount of banks
  const uint32_t bank_count = static_cast<uint32_t>(banks.size());
  std::memcpy(header.data() + 16, &bank_count, sizeof(bank_count));
  // bytes 20..63: padding (already zero)
  out.write(reinterpret_cast<const char*>(header.data()), header.size());

  // put each bank into the file sequentially
  for (const auto& bank : banks) {
    out.write(reinterpret_cast<const char*>(bank.data()), BANK_BYTES);
  }

  out.close();
  if (!out) {
    error = "Error writing output file: " + output_path;
    return false;
  }

  return true;
}
