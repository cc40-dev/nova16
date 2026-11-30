#include "assembler.hpp"

#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

static const std::unordered_map<std::string, uint16_t> regname_to_num{
    {"A", 0}, {"B", 1}, {"C", 2}, {"D", 3},
    {"E", 4}, {"F", 5}, {"G", 6}, {"I", 7}
};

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
    {"JAZ", {0b11101, 1, 0}},  {"HLT", {0b11110, 0, 0}}
};

void syntax_error(std::string snippet) {
  std::cerr << "Invalid syntax: " << snippet << '\n';
}

void print_usage(std::string argvzero) {
  std::cerr
    << "Usage: \n"
    << argvzero << " <input_file.asm>\n"
    << argvzero << " <input_file.asm> -o <output_path>";
}

int main(int argc, char *argv[]) {

  //  TODO: I know this is ugly code, I will refactor later when needed

  if ((argc != 2) && (argc != 4)) {
    print_usage(argv[0]);
    return 1;
  }

  if (argc == 4 && std::string(argv[2]) != "-o") {
    print_usage(argv[0]);
    return 1;
  }

  std::string input_path = argv[1];
  if (!input_path.ends_with(".asm")) {
    std::cerr << "Input file must have .asm extension" << '\n';
    return 1;
  }

  std::string output_path;
  if (argc == 2) {
    output_path =
        input_path.substr(0, input_path.length() - 4) + ".bin";
  } else {
    output_path = std::string(argv[3]);
  }

  std::ifstream input_file(input_path);
  if (!input_file.is_open()) {
    std::cerr << "Could not open input file: " << input_path << '\n';
    return 1;
  }

  std::vector<LineData> lines;
  std::unordered_map<std::string, uint16_t> label_to_addr;
  uint16_t current_addr = 0;

  // first pass: split lines into tokens and determine labels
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
      int padding_amount = (align_amount - (current_addr % align_amount)) % align_amount;
      current_addr += padding_amount;
      lines.push_back(ld);
      continue;

    } else if (ld.tokens[0] == ".include") {
      std::ifstream include_file(ld.tokens[1], std::ios::binary | std::ios::ate);

      if (!include_file.is_open()) {
        std::cerr << "Could not open include file: " << ld.tokens[1] << std::endl;
        return 1;
      }

      std::streamsize size = include_file.tellg();
      current_addr += (size + 1) / 2;
      lines.push_back(ld);
      continue;
    }

    lines.push_back(ld);
    current_addr += 1;
  }

  // second pass: assembler machine code
  std::ofstream output_file(output_path, std::ios::binary);
  if (!output_file.is_open()) {
    std::cerr << "Could not open output file: " << output_path << std::endl;
    return 1;
  }

  uint16_t pc = 0;
  for (const auto &ld : lines) {
    if (ld.is_label)
      continue;
    const auto &tokens = ld.tokens;

    if (tokens[0] == ".number") {
      int number_int = std::stoi(tokens[1], nullptr, 0);
      uint16_t number = static_cast<uint16_t>(number_int);
      output_file.write(reinterpret_cast<const char *>(&number), 2);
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
        output_file.write(reinterpret_cast<const char *>(&zero), 2);
        pc += 1;
      }
      continue;
    } else if (tokens[0] == ".align") {
      int align_amount = std::stoi(tokens[1], nullptr, 0);
      int padding_amount = (align_amount - (pc % align_amount)) % align_amount;
      uint16_t zero = 0;
      for (int i = 0; i < padding_amount; i++) {
        output_file.write(reinterpret_cast<const char *>(&zero), 2);
        pc += 1;
      }
      continue;
    } else if (tokens[0] == ".include") {
      std::ifstream include_file(tokens[1], std::ios::binary | std::ios::ate);
      if (!include_file.is_open()) {
        std::cerr << "Could not open include file: " << tokens[1] << std::endl;
        return 1;
      }
      std::streamsize size = include_file.tellg();
      include_file.seekg(0);
      output_file << include_file.rdbuf();
      pc += (size + 1) / 2;
      continue;
    } else if (!opname_to_info.contains(tokens[0])) {
      syntax_error(ld.line);
      return 1;
    }
    const auto &opinfo = opname_to_info.at(tokens[0]);
    uint16_t instruction = opinfo.opcode << 11;

    if (opinfo.immediate_count) {
      if (tokens.size() != 2) {
        syntax_error(ld.line);
        return 1;
      }

      int immediate_int;
      if (label_to_addr.contains(tokens[1])) {
        // calculate address relative to label
        int target = label_to_addr[tokens[1]];
        immediate_int = target - (pc + 1); // assuming immediate is relative to PC+1
      } else {
        try {
          int target = std::stoi(tokens[1], nullptr, 0);
          switch (opinfo.opcode){
            case Op::JMP:
            case Op::JZ:
            case Op::JC:
            case Op::JANZ:
            case Op::JAZ:
              // calculate relatively for those
              immediate_int = target - (pc + 1);
              break;
            default:
              immediate_int = target;
              break;
          }
          immediate_int = std::stoi(tokens[1], nullptr, 0);
        } catch (const std::exception &) {
          syntax_error(ld.line);
          return 1;
        }
      }

      if (immediate_int > 2047 || immediate_int < -1024) {
        syntax_error(ld.line);
        return 1;
      } else if (immediate_int < 0) {
        instruction |= static_cast<uint16_t>(2048 + immediate_int);
      } else {
        instruction |= static_cast<uint16_t>(immediate_int);
      }
    } else {
      if (tokens.size() != opinfo.reg_count + 1) {
        syntax_error(ld.line);
        return 1;
      }
      for (int i = 1; i < opinfo.reg_count + 1; i++) {
        if (!regname_to_num.contains(tokens[i])) {
          syntax_error(ld.line);
          return 1;
        }
        instruction |= regname_to_num.at(tokens[i])
                       << (3 * (opinfo.reg_count - i));
      }
    }

    output_file.write(reinterpret_cast<const char *>(&instruction), 2);
    pc++;
  }

  return 0;
}
