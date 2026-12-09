#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

struct OperatorInfo {
  uint16_t opcode;
  int immediate_count;
  int reg_count;
};

struct LineData {
  std::string line;
  std::vector<std::string> tokens;
  bool is_label;
  std::string label_name;
};

struct Assembler {
  std::string input_path;
  std::string output_path;
  std::vector<LineData> lines = {};
  std::unordered_map<std::string, uint16_t> label_to_addr;
  std::string error_line;
  std::string error;

  bool validate_input_file_name(); // make sure input file name is valid
  void default_output_file();      // generates a default output file name
  bool collect_lines();   // pass 1, collect all the data from file into lines
  bool generate_binary(); // pass 2, generate the binary from lines
};
