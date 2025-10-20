#pragma once
#include "common.h"
#include "value.h"

using opcode = enum {
  op_constant, // 8 bit operand (constant index)
  op_constant_mid, // 16 bit operand (constant index)
  op_constant_long, // 24 bit operand (constant index)
  op_equal,
  op_not_equal,
  op_greater,
  op_greater_equal,
  op_less,
  op_less_equal,
  op_add,
  op_sub,
  op_mul,
  op_div,
  op_not,
  op_negate, // push(-pop), unary negation.
  op_nil,
  op_true,
  op_false,
  op_return,
};

class chunk {
public:
  std::vector<uint8_t> data_;
  std::vector<uint8_t> lines_;
  std::vector<lox_value> constant_;

  chunk();
  explicit chunk(const std::vector<uint8_t>& data);

  void write_data(const uint8_t &byte, size_t line);
  void emit_uinteger(size_t value, int byte_count, size_t line);
  size_t write_constant(lox_value value, size_t line);
  [[nodiscard]] uint8_t read_byte(const size_t& offset) const;
  [[nodiscard]] size_t read_uinteger(const size_t& offset, int byte_count) const;
  [[nodiscard]] lox_value read_constant(const size_t& offset) const;
  [[nodiscard]] size_t get_size() const;
  [[nodiscard]] size_t get_line(const size_t& offset) const;

  // Debug
  void disassemble(const std::string& name) const;
  [[nodiscard]] size_t disassemble_instruction(size_t offset) const;

  static size_t simple_instruction(const std::string& name, size_t offset) ;
  [[nodiscard]] size_t constant_instruction(const std::string& name, size_t offset, bool is_long = false) const;
};