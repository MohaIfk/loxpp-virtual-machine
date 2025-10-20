#include "scanner.h"

#include <cstring>

enum char_class : uint8_t {
  class_none = 0,
  class_digit = 1 << 0,
  class_alpha = 1 << 1,
  class_whitespace = 1 << 2
};

token_type token_lookup_table[128];
uint8_t class_lookup_table[128];

void init_class_lookup() {
  for (int i = 0; i < 128; i++) class_lookup_table[i] = class_none;
  for (char c = '0'; c <= '9'; c++) class_lookup_table[c] |= class_digit;
  for (char c = 'a'; c <= 'z'; c++) class_lookup_table[c] |= class_alpha;
  for (char c = 'A'; c <= 'Z'; c++) class_lookup_table[c] |= class_alpha;
  class_lookup_table['_'] |= class_alpha;

  class_lookup_table[' '] |= class_whitespace;
  class_lookup_table['\t'] |= class_whitespace;
  class_lookup_table['\r'] |= class_whitespace;
}

void init_token_lookup() {
  for (int i = 0; i < 128; i++) token_lookup_table[i] = token_none;
  token_lookup_table['('] = token_left_paren;
  token_lookup_table[')'] = token_right_paren;
  token_lookup_table['{'] = token_left_brace;
  token_lookup_table['}'] = token_right_brace;
  token_lookup_table[';'] = token_semicolon;
  token_lookup_table[','] = token_comma;
  token_lookup_table['.'] = token_dot;
  token_lookup_table['-'] = token_minus;
  token_lookup_table['+'] = token_plus;
  token_lookup_table['/'] = token_slash;
  token_lookup_table['*'] = token_star;
}

inline bool is_digit(const char c) {
  return c > 0 && class_lookup_table[static_cast<uint8_t>(c)] & class_digit;
}

inline bool is_alpha(const char c) {
  return c > 0 && class_lookup_table[static_cast<uint8_t>(c)] & class_alpha;
}

inline bool is_whitespace(const char c) {
  return c > 0 && class_lookup_table[static_cast<uint8_t>(c)] & class_whitespace;
}

scanner::scanner() {
  init_class_lookup();
  init_token_lookup();
}

inline bool scanner::is_at_end() const {
  return current_ >= source_.data() + source_.size();
}

inline char scanner::advance() {
  return *current_++;
}

char scanner::peek(const size_t to = 0) const {
  return current_[to];
}

bool scanner::match(const char c) {
  if (is_at_end() || *current_ != c) return false;
  current_++;
  return true;
}

void scanner::scan(const std::string &source) {
  source_ = source;
  start_ = source_.data();
  current_ = start_;
  line_ = 1;
}

token scanner::scan_token() {
  skip_whitespace();
  start_ = current_;
  if (is_at_end()) return make_token(token_eof);

  char c = advance();

  if (is_alpha(c)) {
    return get_identifier();
  }
  if (is_digit(c)) {
    return get_number();
  }

  token_type type = (c < 128) ? token_lookup_table[static_cast<uint8_t>(c)] : token_none;
  if (type != token_none) return make_token(type);

  // fallback to switch
  switch (c) {
    case '!':
      return make_token(
          match('=') ? token_bang_equal : token_bang);
    case '=':
      return make_token(
          match('=') ? token_equal_equal : token_equal);
    case '<':
      return make_token(
          match('=') ? token_less_equal : token_less);
    case '>':
      return make_token(
          match('=') ? token_greater_equal : token_greater);
    case '"':
      return get_string();
    default:
      break;
  }

  return error_token("Unexpected character.");
}

void scanner::skip_whitespace() {
  for (;;) {
    char c = peek();
    if (is_whitespace(c)) {advance();continue;}
    switch (c) {
      case '\n':
        line_++;
        advance();
        break;
      case '/':
        if (peek(1) == '/') {
          while (peek() != '\n' && !is_at_end()) advance();
        } else {
          return;
        }
        break;
      default:
        return;
    }
  }
}


token scanner::make_token(const token_type tt) const {
  token t;
  t.type = tt;
  t.start = start_;
  t.length = current_ - start_;
  t.line = line_;
  return t;
}

token scanner::error_token(const char* message) {
  token t;
  t.type = token_error;
  t.start = message;
  t.length = std::strlen(message);
  t.line = line_;
  return t;
}

token scanner::get_string() {
  while (peek() != '"' && !is_at_end()) {
    if (peek() == '\n') line_++;
    advance();
  }

  if (is_at_end()) return error_token("Unterminated string.");
  advance();
  return make_token(token_string);
}

token scanner::get_number() {
  while (is_digit(peek())) advance();

  if (peek() == '.') {
    advance();
    while (is_digit(peek())) advance();
  }

  return make_token(token_number);
}

token scanner::get_identifier() {
  while (is_alpha(peek()) || is_digit(peek())) advance();
  return make_token(identifier_type());
}

token_type scanner::identifier_type() const {
  switch (start_[0]) {
    case 'a': return check_keyword(1, 2, "nd", token_and);
    case 'c': return check_keyword(1, 4, "lass", token_class);
    case 'e': return check_keyword(1, 3, "lse", token_else);
    case 'f':
      if (current_ - start_ > 1) {
        switch (start_[1]) {
          case 'a': return check_keyword(2, 3, "lse", token_false);
          case 'o': return check_keyword(2, 1, "r", token_for);
          case 'u': return check_keyword(2, 1, "n", token_fun);
          default: return token_identifier;
        }
      }
      return token_identifier;
    case 'i': return check_keyword(1, 1, "f", token_if);
    case 'n': return check_keyword(1, 2, "il", token_nil);
    case 'o': return check_keyword(1, 1, "r", token_or);
    case 'p': return check_keyword(1, 4, "rint", token_print);
    case 'r': return check_keyword(1, 5, "eturn", token_return);
    case 's': return check_keyword(1, 4, "uper", token_super);
    case 't':
      if (current_ - start_ > 1) {
        switch (start_[1]) {
          case 'h': return check_keyword(2, 2, "is", token_this);
          case 'r': return check_keyword(2, 2, "ue", token_true);
          default: return token_identifier;
        }
      }
      return token_identifier;
    case 'v': return check_keyword(1, 2, "ar", token_var);
    case 'w': return check_keyword(1, 4, "hile", token_while);
    default: return token_identifier;
  }
}

token_type scanner::check_keyword(const int start, const int length, const char *rest, const token_type type) const {
  if (current_ - start_ == start + length &&
    memcmp(start_ + start, rest, length) == 0) {
    return type;
  }
  return token_identifier;
}
