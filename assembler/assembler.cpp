#include "assembler.hpp"
#include "../opcodes/opcodes.hpp"

#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

static const std::unordered_map<std::string, uint16_t> regname_to_num{
  {"A", 0},
  {"B", 1},
  {"C", 2},
  {"D", 3},
  {"E", 4},
  {"F", 5},
  {"G", 6},
  {"I", 7}};

static const std::unordered_map<std::string, OperatorInfo> opname_to_info{
  {"NOP", {0b00000, 0, 0}},  {"JMP", {0b00001, 1, 0}},
  {"JZ", {0b00010, 1, 0}},   {"JC", {0b00011, 1, 0}},
  {"JL", {0b00100, 1, 0}},   {"RET", {0b00101, 0, 0}},
  {"JLR", {0b00110, 0, 1}},  {"JR", {0b00111, 0, 1}},
  {"MV", {0b01000, 0, 2}},   {"SWP", {0b01001, 0, 2}},
  {"CMP", {0b01010, 0, 2}},  {"ST", {0b01011, 1, 0}},
  {"LD", {0b01100, 1, 0}},   {"STR", {0b01101, 0, 2}},
  {"LDR", {0b01110, 0, 2}},  {"CLR", {0b01111, 0, 1}},
  {"INC", {0b10000, 1, 0}},  {"ADD", {0b10010, 0, 2}},
  {"SUB", {0b10011, 0, 2}},  {"AND", {0b10100, 0, 2}},
  {"OR", {0b10101, 0, 2}},   {"XOR", {0b10110, 0, 2}},
  {"NOT", {0b10111, 0, 1}},  {"SHL", {0b11000, 1, 0}},
  {"SHR", {0b11001, 1, 0}},  {"MUL", {0b11010, 0, 2}},
  {"ADDI", {0b11011, 1, 0}}, {"JANZ", {0b11100, 1, 0}},
  {"JAZ", {0b11101, 1, 0}},  {"HLT", {0b11110, 0, 0}}};

bool Assembler::validate_input_file_name() {
  if (!input_path.ends_with(".asm")) {
    return false;
  }
  return true;
}

void Assembler::default_output_file() {
  output_path = input_path.substr(0, input_path.length() - 4) + ".bin";
}

bool Assembler::collect_lines() {
  std::ifstream input_file(input_path);
  if (!input_file.is_open()) {
    error_line = "";
    error = "Could not open file";
    return false;
  }

  uint16_t current_addr = 0;
  std::string line;
  while (std::getline(input_file, line)) {
    LineData ld;
    ld.line = line;
    ld.is_label = false;

    // first we split it into tokens
    std::string current_token;
    for (char c : line) {
      bool comment = false;
      switch (c) {
      case '#':
        comment = true;
        break;
      case ' ':
        if (current_token != "") {
          ld.tokens.push_back(current_token);
        }
        current_token = "";
        break;
      default:
        current_token += c;
        break;
      }
      if (comment)
        break;
    }
    if (current_token != "")
      ld.tokens.push_back(current_token);
    if (ld.tokens.empty())
      continue;

    // and then we see if its a label or something else
    if (ld.tokens[0].back() == ':') {
      ld.is_label = true;
      ld.label_name = ld.tokens[0].substr(0, ld.tokens[0].length() - 1);
      label_to_addr[ld.label_name] = current_addr;
      lines.push_back(ld);
      continue;

    } else if (ld.tokens[0] == ".padding" || ld.tokens[0] == ".skip") {
      int padding_amount = std::stoi(ld.tokens[1], nullptr, 0);
      current_addr += padding_amount;
      lines.push_back(ld);
      continue;

    } else if (ld.tokens[0] == ".align") {
      int align_amount = std::stoi(ld.tokens[1], nullptr, 0);
      int padding_amount =
        (align_amount - (current_addr % align_amount)) % align_amount;
      current_addr += padding_amount;
      lines.push_back(ld);
      continue;

    } else if (ld.tokens[0] == ".include") {
      std::ifstream include_file(
        ld.tokens[1], std::ios::binary | std::ios::ate);

      if (!include_file.is_open()) {
        error_line = line;
        error = "Could not open include file";
        return false;
      }

      std::streamsize size = include_file.tellg();
      current_addr += (size + 1) / 2;
      lines.push_back(ld);
      continue;
    }

    lines.push_back(ld);
    current_addr += 1;
  }

  return true;
}

bool Assembler::generate_binary() {

  // second pass: assembler machine code
  std::ofstream output_file(output_path, std::ios::binary);
  if (!output_file.is_open()) {
    error = "Could not open file";
    error_line = "";
    return false;
  }

  uint16_t pc = 0;
  for (const auto& ld : lines) {
    if (ld.is_label)
      continue;
    const auto& tokens = ld.tokens;

    if (tokens[0] == ".number") {
      int number_int = std::stoi(tokens[1], nullptr, 0);
      uint16_t number = static_cast<uint16_t>(number_int);
      output_file.write(reinterpret_cast<const char*>(&number), 2);
      pc += 1;
      continue;
    } else if (tokens[0] == ".skip") {
      int skip_amount = std::stoi(tokens[1], nullptr, 0);
      pc += skip_amount;
      continue;
    } else if (tokens[0] == ".padding") {
      int padding_amount = std::stoi(tokens[1], nullptr, 0);
      uint16_t zero = 0;
      for (int i = 0; i < padding_amount; i++) {
        output_file.write(reinterpret_cast<const char*>(&zero), 2);
      }
      pc += padding_amount;
      continue;
    } else if (tokens[0] == ".align") {
      int align_amount = std::stoi(tokens[1], nullptr, 0);
      int padding_amount = (align_amount - (pc % align_amount)) % align_amount;
      uint16_t zero = 0;
      for (int i = 0; i < padding_amount; i++) {
        output_file.write(reinterpret_cast<const char*>(&zero), 2);
        pc += 1;
      }
      continue;
    } else if (tokens[0] == ".include") {
      std::ifstream include_file(tokens[1], std::ios::binary | std::ios::ate);
      if (!include_file.is_open()) {
        error = "Could not open include file";
        error_line = ld.line;
        return false;
      }
      std::streamsize size = include_file.tellg();
      include_file.seekg(0);
      output_file << include_file.rdbuf();
      pc += (size + 1) / 2;
      continue;
    } else if (!opname_to_info.contains(tokens[0])) {
      error = "Invalid operator";
      error_line = ld.line;
      return false;
    }
    const auto& opinfo = opname_to_info.at(tokens[0]);
    uint16_t instruction = opinfo.opcode << 11;

    if (opinfo.immediate_count) {
      if (tokens.size() != 2) {
        error = "Only one argument expected for operator, a numerical value or "
                "label.";
        error_line = ld.line;
        return false;
      }

      // target - (pc + 1) for relative jumps
      bool is_relative = false;
      switch (opinfo.opcode) {
      case Op::JMP:
      case Op::JZ:
      case Op::JC:
      case Op::JANZ:
      case Op::JAZ:
      case Op::JL:
        is_relative = true;
        break;
      default:
        break;
      }

      int immediate_int;
      try {
        int target;
        if (label_to_addr.contains(tokens[1])) {
          target = label_to_addr[tokens[1]];
        } else {
          target = std::stoi(tokens[1], nullptr, 0);
        }
        immediate_int = is_relative ? target - (pc + 1) : target;
      } catch (const std::exception&) {
        error =
          "This operator expects a numeric value or label in the assembler";
        error_line = ld.line;
        return false;
      }

      if (immediate_int > 2047 || immediate_int < -1024) {
        error = "Number too big/small";
        error_line = ld.line;
        return false;
      } else if (immediate_int < 0) {
        instruction |= static_cast<uint16_t>(2048 + immediate_int);
      } else {
        instruction |= static_cast<uint16_t>(immediate_int);
      }
    } else {
      if (tokens.size() != opinfo.reg_count + 1) {
        error = "Operator expects " + std::to_string(opinfo.reg_count) +
                " Registers, recieved " + std::to_string(tokens.size() - 1) +
                " arguments instead";
        error_line = ld.line;
        return false;
      }
      for (int i = 1; i < opinfo.reg_count + 1; i++) {
        if (!regname_to_num.contains(tokens[i])) {
          error = "Invalid register";
          error_line = ld.line;
          return false;
        }
        instruction |= regname_to_num.at(tokens[i])
                       << (3 * (opinfo.reg_count - i));
      }
    }

    output_file.write(reinterpret_cast<const char*>(&instruction), 2);
    pc++;
  }

  return true;
}
