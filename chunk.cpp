#include "chunk.h"
#include "value.h"

chunk::chunk() : constant_() {}

chunk::chunk(const std::vector<uint8_t> &data) : data_(data) {}

size_t chunk::write_constant(const lox_value value, const size_t line) {
  constant_.push_back(value);
  size_t constant_index = constant_.size() - 1;
  if (constant_index < (1ull << 8)) {
    write_data(op_constant, line);
    emit_uinteger(constant_index, 1, line);
  } else if (constant_index < (1ull << 16)) {
    write_data(op_constant_mid, line);
    emit_uinteger(constant_index, 2, line);
  } else if (constant_index < (1ull << 24)) {
    write_data(op_constant_long, line);
    emit_uinteger(constant_index, 3, line);
  } else {
    throw std::runtime_error("chunk::write_constant : constant too large");
  }
  return constant_index;
}

void chunk::write_data(const uint8_t &byte, size_t line) {
  data_.push_back(byte);
  if (line == lines_.size() + 1) {
    lines_.push_back(data_.size() - 1);
  } else if (line == lines_.size()) {
    lines_.back() = data_.size() - 1;
  } else {
    throw std::runtime_error("invalid line");
  }
}

void chunk::emit_uinteger(const size_t value, const int byte_count, size_t line) {
  for (int i = 0; i < byte_count; ++i) {
    uint8_t byte = (value >> (i * 8)) & 0xFF; // little-endian
    write_data(byte, line);
  }
}

size_t chunk::read_uinteger(const size_t &offset, int byte_count) const {
  size_t value = 0;
  for (int i = 0; i < byte_count; ++i) {
    value |= static_cast<size_t>(data_[i + offset]) << (i * 8);
  }
  return value;
}

uint8_t chunk::read_byte(const size_t &offset) const {
  return data_.at(offset);
}

lox_value chunk::read_constant(const size_t &offset) const {
  return constant_.at(offset);
}

size_t chunk::get_size() const {
  return data_.size();
}

size_t chunk::get_line(const size_t &offset) const {
  size_t lo = 0, hi = lines_.size() - 1;
  while (lo < hi) {
    size_t mid = (hi + lo) / 2;
    if (lines_.at(mid) < offset) {
      lo = mid + 1;
    } else {
      hi = mid;
    }
  }
  return lo + 1;
}

void chunk::disassemble(const std::string& name) const {
  std::cout << "chunk::disassemble\n"
            << "chunk::size: " << get_size() << "\n"
            << "chunk::name: " << name <<  std::endl;

  size_t i = 0;
  while (i < get_size()) {
      i = disassemble_instruction(i);
  }
}

size_t chunk::disassemble_instruction(size_t offset) const {
  std::cout << std::format("{:04d} | ", offset);
  if (auto line = get_line(offset); offset > 0 && line == get_line(offset - 1)) {
    std::cout << "   | | ";
  } else {
    std::cout << std::format("{:4d} | ", line);
  }
  switch (data_[offset]) {
    case op_constant:
      return constant_instruction("OP_CONSTANT", offset);
    case op_constant_mid:
      return constant_instruction("OP_CONSTANT_MID", offset, true);
    case op_constant_long:
      return constant_instruction("OP_CONSTANT_LONG", offset, true);
    case op_equal:
      return  simple_instruction("OP_EQUAL", offset);
    case op_not_equal:
      return  simple_instruction("OP_NOT_EQUAL", offset);
    case op_greater:
      return  simple_instruction("OP_GREATER", offset);
    case op_greater_equal:
      return  simple_instruction("OP_GREATER_EQUAL", offset);
    case op_less:
      return  simple_instruction("OP_LESS", offset);
    case op_less_equal:
      return  simple_instruction("OP_LESS_EQUAL", offset);
    case op_nil:
      return simple_instruction("OP_NIL", offset);
    case op_true:
      return simple_instruction("OP_TRUE", offset);
    case op_false:
      return simple_instruction("OP_FALSE", offset);
    case op_add:
      return simple_instruction("OP_ADD", offset);
    case op_sub:
      return simple_instruction("OP_SUB", offset);
    case op_mul:
      return simple_instruction("OP_MUL", offset);
    case op_div:
      return simple_instruction("OP_DIV", offset);
    case op_not:
      return simple_instruction("OP_NOT", offset);
    case op_negate:
      return simple_instruction("OP_NEGATE", offset);
    case op_return:
      return simple_instruction("OP_RETURN", offset);
    default:
      std::cout << std::format("Unknown opcode {:04d}\n", offset) << std::endl;
      return offset + 1;
  }
}

size_t chunk::simple_instruction(const std::string& name, const size_t offset) {
  std::cout << name << std::endl;
  return  offset + 1;
}

size_t chunk::constant_instruction(const std::string &name, size_t offset, bool is_long) const {
  size_t constant_index = 0;
  if (is_long) {
    constant_index = read_uinteger(offset+1, 3);
  } else {
    constant_index = read_byte(offset+1);
  }
  std::cout << std::format("{:16} | {:4d} |", name, constant_index) << " '";
  std::cout << constant_[constant_index].getValueAsString() << "' type: " << constant_[constant_index].getTypeAsString() << std::endl;
  return offset + (is_long? 4:2);
}
