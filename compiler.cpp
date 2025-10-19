#include "compiler.h"

#include "chunk.h"
#include "value.h"

compiler::compiler() : parser_{}, had_error_(false), compiling_chunk_(nullptr) {}

bool compiler::has_error() const {
  return had_error_;
}

void compiler::advance() {
  parser_[0] = parser_[1];
  for (;;) {
    parser_[1] = scanner_.scan_token();
    if (parser_[1].type == token_error) break;

    error(1);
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
}

void compiler::expression() {

}

void compiler::grouping() {
  expression();
  consume(token_right_paren, "Expect ')' after expression.");
}

void compiler::unary() {
  token_type op = parser_[0].type;
  expression();
  switch (op) {
    case token_minus:
      emit_byte(op_negate);
      break;
    default: return;
  }
}


void compiler::number() {
  const lox_value value = strtod(parser_[0].start, nullptr);
  current_chunk_->write_constant(value, parser_[0].line);
}