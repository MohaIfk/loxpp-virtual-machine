#pragma once
#include "chunk.h"
#include "common.h"
#include "scanner.h"

class compiler {
  scanner scanner_;
  token parser_[2];
  bool had_error_ = false;
  bool panic_mode_ = false;
  chunk* compiling_chunk_;
  chunk* current_chunk_;
public:
  compiler();
  bool has_error() const;
  void advance();
  void consume(token_type type, const std::string &msg);
  void emit_byte(uint8_t byte) const;
  void emit_bytes(uint8_t byte1, uint8_t byte2) const;

  void error(uint8_t i, const std::string &msg = "");

  bool compile(const std::string &source, chunk *chunk);
  void end_compiler() const;

  void expression();
  void grouping();
  void unary();
  void number();
};
