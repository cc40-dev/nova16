#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct OperatorInfo{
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
