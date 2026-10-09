#include "assembler.hpp"

#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

static const std::unordered_map<std::string, uint16_t> regname_to_num{
    {"A", 0}, {"B", 1}, {"R0", 2}, {"R1", 3}, {"R2", 4}, {"R3", 5}, {"I", 6}
};

static const std::unordered_map<std::string, OperatorInfo> opname_to_info{
    {"NOP", {0b00000, 0, 0}}, {"JMP", {0b00001, 1, 0}},
    {"JZ",  {0b00010, 1, 0}}, {"JC", {0b00011, 1, 0}},
    {"JL",  {0b00100, 1, 0}}, {"RET", {0b00101, 0, 0}},
    {"JLR", {0b00110, 0, 1}}, {"JR", {0b00111, 0, 1}},
    {"MV",  {0b01000, 0, 2}}, {"SWP", {0b01010, 0, 2}},
    {"ST",  {0b01011, 1, 0}}, {"LD", {0b01100, 1, 0}},
    {"STR", {0b01101, 0, 1}}, {"LDR", {0b01110, 0, 1}},
    {"CLR", {0b01111, 0, 1}}, {"INC", {0b10000, 1, 0}},
    {"ADD", {0b10010, 0, 0}}, {"SUB", {0b10011, 0, 0}},
    {"AND", {0b10100, 0, 0}}, {"OR", {0b10101, 0, 0}},
    {"XOR", {0b10110, 0, 0}}, {"NOT", {0b10111, 0, 0}},
    {"SHL", {0b11000, 0, 0}}, {"SHR", {0b11001, 0, 0}},
    {"MUL", {0b11010, 0, 0}}, {"ADDI", {0b11011, 1, 0}},
    {"JNZ", {0b11100, 1, 0}},
};

void syntax_error(std::string snippet) {
  std::cerr << "Invalid syntax: " << snippet << '\n';
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    std::cerr << "Usage: " << argv[0] << " <input_file.novasm>" << std::endl;
    return 1;
  }

  std::string input_path = argv[1];
  if (input_path.length() < 7 ||
      input_path.substr(input_path.length() - 7) != ".novasm") {
    std::cerr << "Input file must have .novasm extension" << std::endl;
    return 1;
  }

  std::string output_path =
      input_path.substr(0, input_path.length() - 7) + ".novadisc";

  std::ifstream input_file(input_path);
  if (!input_file.is_open()) {
    std::cerr << "Could not open input file: " << input_path << std::endl;
    return 1;
  }

  std::ofstream output_file(output_path, std::ios::binary);
  if (!output_file.is_open()) {
    std::cerr << "Could not open output file: " << output_path << std::endl;
    return 1;
  }

  std::string line;
  while (std::getline(input_file, line)) {
    uint16_t instruction;
    std::string tokenthingy;
    std::vector<std::string> things;
    for (char c : line) {
      bool comment = false;
      switch (c) {
      case '#':
        comment = true;
        break;
      case ' ':
        if (tokenthingy != "") {
          things.push_back(tokenthingy);
        }
        tokenthingy = "";
        break;
      default:
        tokenthingy += c;
        break;
      }
      if (comment) {
        break;
      }
    }
    if (tokenthingy != "") {
      things.push_back(tokenthingy);
    }
    if (things.empty()) {
      continue;
    }
    if (!opname_to_info.contains(things[0])) {
      syntax_error(line);
      continue;
    }
    const auto &opinfo = opname_to_info.at(things[0]);
    instruction = opinfo.opcode << 11;

    if (opinfo.immediate_count) {
      if (things.size() != 2) {
        syntax_error(line);
      }
      int immediate_int;
      try {
        immediate_int = std::stoi(things[1]);
      } catch (const std::exception &) {
        syntax_error(line);
      }
      if (immediate_int > 2047 || immediate_int < -1024) {
        syntax_error(line);
      } else if (immediate_int < 0) {
        instruction += static_cast<uint16_t>(2048 - immediate_int);
      } else {
        instruction += static_cast<uint16_t>(immediate_int);
      }
    } else {
      if (things.size() != opinfo.reg_count + 1) {
        syntax_error(line);
      }
      for (int i = 1; i < opinfo.reg_count + 1; i++) {
        if (!regname_to_num.contains(things[i])) {
          syntax_error(line);
        }
        instruction += regname_to_num.at(things[i]) << (3 * (opinfo.reg_count - i));
      }
    }
    output_file.write(reinterpret_cast<const char *>(&instruction), 2);
  }

  std::cout << "Assembled to " << output_path << '\n';

  return 0;
}
