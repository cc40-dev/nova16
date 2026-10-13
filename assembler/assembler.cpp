#include "assembler.hpp"

#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

static const std::unordered_map<std::string, uint16_t> regname_to_num{
    {"A", 0},  {"B", 1},  {"R0", 2}, {"R1", 3},
    {"R2", 4}, {"R3", 5}, {"I", 6},  {"L", 7}};

static const std::unordered_map<std::string, OperatorInfo> opname_to_info{
    {"NOP", {0b00000, 0, 0}},  {"JMP", {0b00001, 1, 0}},
    {"JZ", {0b00010, 1, 0}},   {"JC", {0b00011, 1, 0}},
    {"JL", {0b00100, 1, 0}},   {"RET", {0b00101, 0, 0}},
    {"JLR", {0b00110, 0, 1}},  {"JR", {0b00111, 0, 1}},
    {"MV", {0b01000, 0, 2}},   {"SWP", {0b01001, 0, 2}},
    {"ST", {0b01011, 1, 0}},   {"LD", {0b01100, 1, 0}},
    {"STR", {0b01101, 0, 2}},  {"LDR", {0b01110, 0, 2}},
    {"CLR", {0b01111, 0, 1}},  {"INC", {0b10000, 1, 0}},
    {"ADD", {0b10010, 0, 2}},  {"SUB", {0b10011, 0, 2}},
    {"AND", {0b10100, 0, 2}},  {"OR", {0b10101, 0, 2}},
    {"XOR", {0b10110, 0, 2}},  {"NOT", {0b10111, 0, 1}},
    {"SHL", {0b11000, 1, 0}},  {"SHR", {0b11001, 1, 0}},
    {"MUL", {0b11010, 0, 2}},  {"ADDI", {0b11011, 1, 0}},
    {"JANZ", {0b11100, 1, 0}}, {"JAZ", {0b11101, 1, 0}},
    {"HLT", {0b11110, 0, 0}}};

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

  // TODO: Ideally I want to add support for labels soon, as well as
  //       raw data insertion.

  std::string line;
  while (std::getline(input_file, line)) {
    uint16_t instruction;
    std::string current_token;
    std::vector<std::string> tokens;

    // hashtags for comments, and tokens in lines are space seperated.
    for (char c : line) {
      bool comment = false;
      switch (c) {
      case '#':
        comment = true;
        break;
      case ' ':
        if (current_token != "") {
          tokens.push_back(current_token);
        }
        current_token = "";
        break;
      default:
        current_token += c;
        break;
      }
      if (comment) {
        break;
      }
    }
    if (current_token != "") {
      tokens.push_back(current_token);
    }
    if (tokens.empty()) {
      continue;
    }
    if (!opname_to_info.contains(tokens[0])) {
      syntax_error(line);
      return 1;
    }
    const auto &opinfo = opname_to_info.at(tokens[0]);
    // opcode goes to first 5 bits of instruction
    instruction = opinfo.opcode << 11;

    // in nova16 the instruction either has an immediate or registers not both
    // this checks if its going to expect registers or immediate value

    if (opinfo.immediate_count) {
      if (tokens.size() != 2) {
        syntax_error(line);
        return 1;
      }
      int immediate_int;
      try {
        immediate_int = std::stoi(tokens[1]);
      } catch (const std::exception &) {
        syntax_error(line);
        return 1;
      }

      // allows signed or unsigned immediate input but converts it to 11 bit
      // format before putting in instruction
      if (immediate_int > 2047 || immediate_int < -1024) {
        syntax_error(line);
        return 1;
      } else if (immediate_int < 0) {
        instruction |= static_cast<uint16_t>(2048 + immediate_int);
      } else {
        instruction |= static_cast<uint16_t>(immediate_int);
      }
    } else {
      if (tokens.size() != opinfo.reg_count + 1) {
        syntax_error(line);
        return 1;
      }
      // if no registers it doesnt do this loop
      for (int i = 1; i < opinfo.reg_count + 1; i++) {
        if (!regname_to_num.contains(tokens[i])) {
          syntax_error(line);
          return 1;
        }
        instruction |= regname_to_num.at(tokens[i])
                       << (3 * (opinfo.reg_count - i));
      }
    }

    // write instruction to file
    output_file.write(reinterpret_cast<const char *>(&instruction), 2);
  }

  std::cout << "Assembled to " << output_path << '\n';

  return 0;
}
