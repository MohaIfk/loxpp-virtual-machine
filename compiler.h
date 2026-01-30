#pragma once
#include "chunk.h"
#include "common.h"
#include "scanner.h"

typedef enum {
  prec_none,
  prec_assignment, // =
  prec_or, // or
  prec_and, // and
  prec_equality, // == !=
  prec_comparison, // < > <= >=
  prec_term, // + -
  prec_factor, // * /
  prec_unary, // ! -
  prec_call, // . ()
  prec_primary
} precedence;

class compiler;

typedef void (compiler::*parse_fn)();

typedef struct {
  parse_fn prefix;
  parse_fn infix;
  precedence prece;
} parse_rule;

class compiler {
  scanner scanner_;
  token parser_[2];
  bool had_error_ = false;
  bool panic_mode_ = false;
  chunk* compiling_chunk_;
  chunk* current_chunk_{};
  parse_rule rules_[40]{};

public:
  compiler();
  [[nodiscard]] bool has_error() const;
  void advance();
  void consume(token_type type, const std::string &msg);
  void emit_byte(uint8_t byte) const;
  void emit_bytes(uint8_t byte1, uint8_t byte2) const;

  void error(uint8_t i, const std::string &msg = "");

  bool compile(const std::string &source, chunk *chunk);
  void end_compiler() const;
  parse_rule* get_rule(token_type type);

  void binary();
  void expression();
  void grouping();
  void unary();
  void parse_precedence(precedence precedence);
  void number();
  void literal();
  void string();
};
