#include <cstdint>
#include <iostream>
#include <vector>
#include <fstream>

void print_usage(std::string argv_zero){
  std::cout << "Usage: \n";
  std::cout << argv_zero << " <file1.novadisc> <file2.novadisc> .. <file_n.novadisc>\n";
}

int main(int argc, char* argv[]) {
  if (argc < 2) {
    print_usage(argv[0]);
    return 1;
  }

  std::vector<uint16_t[65536]> cartridge{};

  for (int i = 1; i < argc; i++) {
    std::ifstream input_file(argv[i]);
      if (!input_file.is_open()) {
        std::cerr << "Could not open input file: " << argv[i] << '\n';
        return 1;
      }
    }

  return 0;
}
