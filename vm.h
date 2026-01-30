#pragma once

#include "common.h"
#include "chunk.h"
#include "compiler.h"

typedef  enum {
  interpret_ok,
  interpret_compile_error,
  interpret_runtime_error
} interpret_result;

class vm {
  std::unique_ptr<chunk> chunk_;
  uint8_t* ip_;
  lox_value* stack_;
  lox_value* stack_top_;
  size_t stack_capacity_;

  compiler compiler_;
public:
  vm();
  ~vm();

  void push(lox_value value);
  lox_value pop();
  void grow();

  interpret_result interpret(const std::string &source);
  interpret_result run();
  void freeVM();

  void runtime_error(std::string_view message);
};