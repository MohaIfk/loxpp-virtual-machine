#pragma once
#include "common.h"
#include "value.h"

using opcode = enum {
  op_constant, // 8 bit operand (constant index)
  op_constant_mid, // 16 bit operand (constant index)
  op_constant_long, // 24 bit operand (constant index)
  op_add,
  op_sub,
  op_mul,
  op_div,
  op_negate, // push(-pop), unary negation.
  op_return,
};

class chunk {
public:
  std::vector<uint8_t> data_;
  std::vector<uint8_t> lines_;
  std::vector<lox_value> constant_;

  chunk();
  explicit chunk(const std::vector<uint8_t>& data);

  void write_data(const uint8_t& byte, int line);
  void emit_uinteger(size_t value, int byte_count, int line);
  size_t write_constant(lox_value constant, int line);
  uint8_t read_byte(const size_t& offset) const;
  size_t read_uinteger(const size_t& offset, int byte_count) const;
  lox_value read_constant(const size_t& offset) const;
  size_t get_size() const;
  size_t get_line(const size_t& offset) const;

  // Debug
  void disassemble(std::string name) const;
  size_t disassemble_instruction(size_t offset) const;

  size_t simple_instruction(const std::string& name, size_t offset) const;
  size_t constant_instruction(const std::string& name, size_t offset, bool is_long = false) const;
};