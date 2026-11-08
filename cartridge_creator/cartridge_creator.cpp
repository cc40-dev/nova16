#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

constexpr std::size_t BANK_WORDS = 16384;
constexpr std::size_t BANK_BYTES = BANK_WORDS * sizeof(uint16_t);  // 32768
constexpr std::size_t MAX_BANKS = 65536;

void print_usage(const std::string& argv_zero) {
  std::cout
    << "Usage:\n"
    << argv_zero << " <file1.bin> <file2.novadisc> .. <file_65536.novadisc> -o fileout.rom\n"
    << "Example:\n"
    << argv_zero << " hello.novadisc bye.novadisc meow.novadisc -o myprogram.rom\n";
}

int main(int argc, char* argv[]) {

  const std::string tag = "MYCPU_CART";

  int filecount;  // not actually the file count but rather 1 more than it
  std::string filename;
  if (argc >= 3 && static_cast<std::string>(argv[argc - 2]) == "-o") {
    filecount = argc - 2;
    filename = argv[argc - 1];
  } else {
    filecount = argc;
    filename = "output.rom";
  }

  if (filecount < 2) {
    std::cerr << "No input files given\n";
    print_usage(argv[0]);
    return 1;
  }
  if (static_cast<std::size_t>(filecount - 1) > MAX_BANKS) {
    std::cerr << "Max amount of banks in cartridge is " << MAX_BANKS << '\n';
    return 1;
  }

  std::vector<std::array<uint16_t, BANK_WORDS>> banks{};

  for (int i = 1; i < filecount; i++) {
    std::ifstream input_file(argv[i], std::ios::binary);
    if (!input_file.is_open()) {
      std::cerr << "Could not open input file: " << argv[i] << '\n';
      return 1;
    }

    input_file.seekg(0, std::ios::end);
    const std::streamoff size = input_file.tellg();
    input_file.seekg(0, std::ios::beg);

    if (size < 0 || static_cast<std::size_t>(size) > BANK_BYTES) {
      std::cerr
        << "Input file too large ("
        << size
        << " bytes, max "
        << BANK_BYTES
        << "): "
        << argv[i]
        << '\n';
      return 1;
    }

    // fill bank with data as far as possible
    // the rest should be zeroes
    auto& bank = banks.emplace_back();
    input_file.read(reinterpret_cast<char*>(bank.data()), size);
    if (input_file.gcount() != size) {
      std::cerr << "Error reading input file: " << argv[i] << '\n';
      return 1;
    }
  }

  std::ofstream out(filename, std::ios::binary | std::ios::trunc);
  if (!out.is_open()) {
    std::cerr << "Could not open output file: " << filename << '\n';
    return 1;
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
    std::cerr << "Error writing output file: " << filename << '\n';
    return 1;
  }

  return 0;
}
