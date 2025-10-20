#pragma once
#include "common.h"

using token_type = enum {
  // single-character tokens.
  token_left_paren, token_right_paren,
  token_left_brace, token_right_brace,
  token_comma, token_dot, token_minus, token_plus,
  token_semicolon, token_slash, token_star,
  // one or two character tokens.
  token_bang, token_bang_equal,
  token_equal, token_equal_equal,
  token_greater, token_greater_equal,
  token_less, token_less_equal,
  // literals.
  token_identifier, token_string, token_number,
  // keywords.
  token_and, token_class, token_else, token_false,
  token_for, token_fun, token_if, token_nil, token_or,
  token_print, token_return, token_super, token_this,
  token_true, token_var, token_while,

  token_error, token_eof, token_none
};

typedef struct {
  token_type type;
  const char* start;
  size_t length;
  int line;
} token;

class scanner {
  std::string source_;

  const char* start_ = nullptr;
  const char* current_ = nullptr;
  size_t line_ = 0;
public:
  scanner();

  bool is_at_end() const;
  char advance();
  char peek(size_t to) const;
  bool match(const char c);

  void scan(const std::string &source);
  void skip_whitespace();

  token scan_token();
  token make_token(token_type tt) const;
  token error_token(const char* message);

  token get_string();
  token get_number();
  token get_identifier();
  token_type identifier_type() const;
  token_type check_keyword(int start, int length, const char* rest, token_type type) const;
};