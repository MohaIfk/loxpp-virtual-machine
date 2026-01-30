#include "compiler.h"

#include <cmath>

#include "chunk.h"
#include "value.h"
#include "obj.h"

compiler::compiler() : parser_{}, compiling_chunk_(nullptr) {
    rules_[token_left_paren] = {&compiler::grouping, nullptr, prec_none};
    rules_[token_right_paren] = {nullptr, nullptr, prec_none};
    rules_[token_left_brace] = {nullptr, nullptr, prec_none};
    rules_[token_right_brace] = {nullptr, nullptr, prec_none};
    rules_[token_comma] = {nullptr, nullptr, prec_none};
    rules_[token_dot] = {nullptr, nullptr, prec_none};
    rules_[token_minus] = {&compiler::unary, &compiler::binary, prec_term};
    rules_[token_plus] = {nullptr, &compiler::binary, prec_term};
    rules_[token_semicolon] = {nullptr, nullptr, prec_none};
    rules_[token_slash] = {nullptr, &compiler::binary, prec_factor};
    rules_[token_star] = {nullptr, &compiler::binary, prec_factor};
    rules_[token_bang] = {&compiler::unary, nullptr, prec_none};
    rules_[token_bang_equal] = {nullptr, &compiler::binary, prec_equality};
    rules_[token_equal] = {nullptr, nullptr, prec_none};
    rules_[token_equal_equal] = {nullptr, &compiler::binary, prec_equality};
    rules_[token_greater] = {nullptr, &compiler::binary, prec_comparison};
    rules_[token_greater_equal] = {nullptr, &compiler::binary, prec_comparison};
    rules_[token_less] = {nullptr, &compiler::binary, prec_comparison};
    rules_[token_less_equal] = {nullptr, &compiler::binary, prec_comparison};
    rules_[token_identifier] = {nullptr, nullptr, prec_none};
    rules_[token_string] = {&compiler::string, nullptr, prec_none};
    rules_[token_number] = {&compiler::number, nullptr, prec_none};
    rules_[token_and] = {nullptr, nullptr, prec_none};
    rules_[token_class] = {nullptr, nullptr, prec_none};
    rules_[token_else] = {nullptr, nullptr, prec_none};
    rules_[token_false] = {&compiler::literal, nullptr, prec_none};
    rules_[token_for] = {nullptr, nullptr, prec_none};
    rules_[token_fun] = {nullptr, nullptr, prec_none};
    rules_[token_if] = {nullptr, nullptr, prec_none};
    rules_[token_nil] = {&compiler::literal, nullptr, prec_none};
    rules_[token_or] = {nullptr, nullptr, prec_none};
    rules_[token_print] = {nullptr, nullptr, prec_none};
    rules_[token_return] = {nullptr, nullptr, prec_none};
    rules_[token_super] = {nullptr, nullptr, prec_none};
    rules_[token_this] = {nullptr, nullptr, prec_none};
    rules_[token_true] = {&compiler::literal, nullptr, prec_none};
    rules_[token_var] = {nullptr, nullptr, prec_none};
    rules_[token_while] = {nullptr, nullptr, prec_none};
    rules_[token_error] = {nullptr, nullptr, prec_none};
    rules_[token_eof] = {nullptr, nullptr, prec_none};
}

bool compiler::has_error() const {
  return had_error_;
}

void compiler::advance() {
  parser_[0] = parser_[1];
  for (;;) {
    parser_[1] = scanner_.scan_token();
    if (parser_[1].type != token_error) break;

    error(0);
  }
}

void compiler::consume(const token_type type, const std::string &msg) {
  if (parser_[1].type == type) {
    advance();
    return;
  }

  error(1, msg);
}

inline void compiler::emit_byte(const uint8_t byte) const {
  current_chunk_->write_data(byte, parser_[0].line);
}

inline void compiler::emit_bytes(const uint8_t byte1, const uint8_t byte2) const {
  current_chunk_->write_data(byte1, parser_[0].line);
  current_chunk_->write_data(byte2, parser_[0].line);
}

inline void compiler::error(uint8_t i, const std::string &msg) {
  if (panic_mode_) return;
  had_error_ = true;
  panic_mode_ = true;
  if (i > 1) throw std::runtime_error("No token with this index");
  std::cerr << std::format("[line {:d}] Error", parser_[i].line);
  if (parser_[i].type == token_eof) std::cerr << " at end";
  else if (parser_[i].type != token_error) std::cerr << " at '" << std::string(parser_[i].start, parser_[i].length) << '\'';
  else {
    std::cerr << ": " << std::string(parser_[i].start, parser_[i].length) << std::endl;
  }
  std::cerr << ": " << msg << std::endl;
}

bool compiler::compile(const std::string &source, chunk *chunk) {
  compiling_chunk_ = chunk;
  current_chunk_ = chunk;
  scanner_.scan(source);
  advance();
  expression();
  consume(token_eof, "Expect end of expression.");
  end_compiler();
  return !had_error_;
}

void compiler::end_compiler() const {
  emit_byte(op_return);
#ifdef DEBUG_PRINT_CODE
  if (!had_error_)
    current_chunk_->disassemble("code");
#endif
}

parse_rule* compiler::get_rule(token_type type) {
  return &rules_[type];
}

void compiler::binary() {
  const token_type op_type = parser_[0].type;
  const parse_rule rule = *get_rule(op_type);
  parse_precedence(static_cast<precedence>(rule.prece + 1));
  switch (op_type) {
    case token_equal_equal: emit_byte(op_equal); break;
    case token_bang_equal: emit_byte(op_not_equal); break;
    case token_greater: emit_byte(op_greater); break;
    case token_greater_equal: emit_byte(op_greater_equal); break;
    case token_less: emit_byte(op_less); break;
    case token_less_equal: emit_byte(op_less_equal); break;
    case token_plus: emit_byte(op_add); break;
    case token_minus: emit_byte(op_sub); break;
    case token_star: emit_byte(op_mul); break;
    case token_slash: emit_byte(op_div); break;
    default: break;
  }
}


void compiler::expression() {
  parse_precedence(prec_assignment);
}

void compiler::grouping() {
  expression();
  consume(token_right_paren, "Expect ')' after expression.");
}

void compiler::unary() {
  token_type op = parser_[0].type;
  parse_precedence(prec_unary);
  switch (op) {
    case token_minus:
      emit_byte(op_negate);
      break;
    case token_bang:
      emit_byte(op_not);
      break;
    default: return;
  }
}

void compiler::parse_precedence(precedence precedence) {
  advance();
  parse_fn prefix_rule = get_rule(parser_[0].type)->prefix;
  if (prefix_rule == nullptr) {
    error(0,"Expect expression.");
    return;
  }

  (this->*prefix_rule)();
  while (precedence <= get_rule(parser_[1].type)->prece) {
    advance();
    parse_fn infix_rule = get_rule(parser_[0].type)->infix;
    (this->*infix_rule)();
  }
}

void compiler::number() {
  constexpr size_t TYPE_BITS = 3;
  constexpr size_t TYPE_MASK = (1 << TYPE_BITS) - 1; // 0b111
  const char *start = parser_[0].start;
  size_t len = parser_[0].length;
  size_t real_len = len >> TYPE_BITS;
  uint8_t type = len & TYPE_MASK;

  lox_value value = {};
  switch (type) {
    case num_int:
      value = lox_value::makeInt(std::strtoll(parser_[0].start, nullptr, 10));
      break;
    case num_double:
      value = lox_value::makeDouble(std::strtod(parser_[0].start, nullptr));
      break;
    case num_hex:
      value = lox_value::makeInt(std::strtoll(parser_[0].start, nullptr, 16));
      break;
    case num_oct:
      value = lox_value::makeInt(std::strtoll(parser_[0].start, nullptr, 8));
      break;
    case num_bin:
      value = lox_value::makeInt(std::strtoll(parser_[0].start, nullptr, 2));
      break;
    case num_nan:
      value = lox_value::makeDouble(std::nan(""));
      break;
    case num_inf:
      value = lox_value::makeDouble(std::numeric_limits<double>::infinity());
      break;
    default:
      error(0,"Expect expression.");
  }
  current_chunk_->write_constant(value, parser_[0].line);
}

void compiler::literal() {
  switch (parser_[0].type) {
    case token_true: emit_byte(op_true); break;
    case token_false: emit_byte(op_false); break;
    case token_nil: emit_byte(op_nil); break;
    default: return;
  }
}

void compiler::string() {
  size_t len = parser_[0].length;
  if (len <= 8) {
    // Use inline string optimization for small strings
    current_chunk_->write_constant(lox_value::makeStr(parser_[0].start, len), parser_[0].line);
  } else {
    // Use heap-allocated string for longer strings
    current_chunk_->write_constant(lox_value::makeObj(lox_obj_string::allocate_string(parser_[0].start, len)), parser_[0].line);
  }
}
