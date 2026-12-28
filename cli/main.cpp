#include "../assembler/assembler.hpp"
#include "../cartridge_creator/cartridge_creator.hpp"
#include "../emulator/emulator.hpp"

#include <algorithm>
#include <iostream>
#include <vector>

// this pretty much mutates subargs to remove -o out, and returns out.
// name sounds weird but i didnt mean it that way
std::string get_out(std::vector<std::string>& subargs) {
  int out_count = 0;
  std::string out = "";
  int out_index = -1;
  for (int i = 0; i < static_cast<int>(subargs.size()); ++i) {
    auto& subarg = subargs[i];
    if (subarg == "-o") {
      if (i >= static_cast<int>(subargs.size()) - 1) {
        std::cerr << "-o must have file path after it\n";
        return "";
      }
      out = subargs[i + 1];
      ++out_count;
      out_index = i;
    }
  }

  if (out_count > 1) {
    std::cerr << "You can only choose one output file\n";
    return "";
  }
  if (out_index != -1) {
    subargs.erase(subargs.begin() + out_index, subargs.begin() + out_index + 2);
  }

  return out;
}

bool run_assembler(std::vector<std::string> subargs) {
  std::string out = get_out(subargs);
  if (subargs.size() != 1) {
    std::cerr << "Must choose one input file\n";
    return false;
  }
  std::string in = subargs[0];
  Assembler assembler{};

  assembler.input_path = in;
  if (!assembler.validate_input_file_name()) {
    std::cerr << "Invalid file name. file must end in .asm\n";
    return false;
  }

  if (out == "") {
    assembler.default_output_file();
  } else {
    assembler.output_path = out;
  }

  if (!assembler.collect_lines()) {
    std::cerr << "Error:\n"
              << assembler.error_line << '\n'
              << assembler.error << '\n';
    return false;
  }

  if (!assembler.generate_binary()) {
    std::cerr << "Error:\n"
              << assembler.error_line << '\n'
              << assembler.error << '\n';
    return false;
  }

  return true;
}
bool run_cart_creator(std::vector<std::string> subargs) {
  CartridgeCreator cart_creator;
  std::string out = get_out(subargs);
  cart_creator.output_path = out == "" ? "output.rom" : out;
  cart_creator.input_paths = subargs;
  if (!cart_creator.create()) {
    std::cerr << "Error:\n" << cart_creator.error << '\n';
    return false;
  }
  return true;
}

bool run_emulator(std::vector<std::string> subargs) {
  Emu emulator{};

  const bool debug = std::ranges::contains(subargs, "-d");
  // drop every -d, leaving only the rom path
  subargs.erase(
    std::remove(subargs.begin(), subargs.end(), "-d"), subargs.end());

  if (subargs.size() != 1) {
    std::cerr << "args for emulate should be:\n"
              << "input_file.rom -d (order does not matter between these 2)\n"
              << "or\n"
              << "input_file.rom\n";
    return false;
  }

  // emulator outputs its own errors for these
  if (!emulator.init()) {
    return false;
  }
  if (!emulator.load_cart(subargs[0])) {
    return false;
  }

  if (debug) {
    if (!emulator.run_debug()) {
      return false;
    }
  } else {
    if (!emulator.run_normal()) {
      return false;
    }
  }
  return true;
}

void print_usage() {
  std::cout
    << '\n'
    << "Usage: nova16 <action> <action_subarguments>\n"
    << "CLI for tooling around the nova16 custom computer architecture.\n"
    << "nova16 runs cartridges, which are built from several assembled .bin "
       "banks.\n\n"
    << "actions:\n\n"
    << "  assemble\n"
    << "    <input_file.asm> [-o output_file.bin]\n"
    << "    default output file is .bin sibling to .asm with same name\n\n"
    << "  cartbuild\n"
    << "    <input_file_1.bin ... input_file_n.bin> [-o output_file.rom]\n"
    << "    default output file is output.rom\n"
    << "    1 to 65536 banks\n\n"
    << "  emulate\n"
    << "    <input_file.rom> [-d]\n"
    << "    -d : debug mode\n"
    << '\n';
}

int main(int argc, char* argv[]) {

  if (argc < 2) {
    print_usage();
    return 1;
  }

  // everything after argv[1]
  std::vector<std::string> subargs(argv + 2, argv + argc);

  if (std::string(argv[1]) == "help") {
    print_usage();
    return 0;
  } else if (std::string(argv[1]) == "emulate") {
    if (!run_emulator(subargs)) {
      return 1;
    }
    return 0;
  } else if (std::string(argv[1]) == "assemble") {
    if (!run_assembler(subargs)) {
      return 1;
    }
    return 0;
  } else if (std::string(argv[1]) == "cartbuild") {
    if (!run_cart_creator(subargs)) {
      return 1;
    }
    return 0;
  }

  print_usage();
  return 1;
}
