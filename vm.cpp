#include "vm.h"
#include "value.h"

#define BINARY_OP(op, stack_top_) \
  do {\
     \
    auto a = stack_top_[-2] op stack_top_[-1];\
    if(a.isUndef()) {\
      std::string msg = "Invalid operation: ";\
      msg += #op; msg += " between " + stack_top_[-2].getTypeAsString() + " and " + stack_top_[-1].getTypeAsString();\
      runtime_error(msg);\
      return interpret_runtime_error;\
    }\
    stack_top_[-2] = a;\
    stack_top_--;\
  } while (0)\

inline size_t read_uinteger(uint8_t* &offset, const int byte_count) {
  size_t value = 0;
  for (int i = 0; i < byte_count; ++i) {
    value |= *(offset++) << (i * 8);
  }
  return value;
}

vm::vm(): chunk_(nullptr), ip_(nullptr), stack_capacity_(STACK_MAX) {
  stack_ = new lox_value[stack_capacity_];
  stack_top_ = stack_;
}

vm::~vm() {
  delete[] stack_;
}

inline void vm::push(const lox_value value) {
  if (stack_top_ == stack_ + stack_capacity_) grow();
  *stack_top_++ = value;
}

inline lox_value vm::pop() {
  return *--stack_top_;
}

inline void vm::grow() {
  const size_t new_capacity = stack_capacity_ * 2;
  const auto new_stack = new lox_value[new_capacity];
  memcpy(new_stack, stack_, stack_capacity_ * sizeof(lox_value));
  stack_top_ = new_stack + (stack_top_ - stack_);
  delete[] stack_;
  stack_ = new_stack;
  stack_capacity_ = new_capacity;
}

interpret_result vm::interpret(const std::string &source) {
  if (chunk_ != nullptr) {
    chunk_.reset();
  }
  chunk_ = std::make_unique<chunk>();

  if (compiler_.compile(source, chunk_.get())) {
    chunk_.reset();
    return interpret_compile_error;
  }

  ip_ = chunk_->data_.data();

  interpret_result result = run();
  freeVM();
  return result;
}

interpret_result vm::run() {
  if (chunk_ == nullptr) {
    throw std::runtime_error("chunk is null.");
  }
  uint8_t instruction;
  lox_value reg[4];
  for (;;) {
#ifdef DEBUG_TRACE_EXECUTION
    std::cout << "          ";
    for (const lox_value* slot = stack_; slot < stack_top_; slot++) {
      std::cout << "[ " << slot->getTypeAsString() << ": " << slot->getValueAsString() << " ]";
    }
    std::cout << "\n";
    chunk_->disassemble_instruction(static_cast<size_t>(ip_ - chunk_->data_.data()));
#endif
    switch (*ip_++) {
      case op_constant: {
        push(chunk_->read_constant(*ip_++));
        break;
      }
      case op_constant_mid: {
        push(chunk_->read_constant(read_uinteger(ip_, 2)));
        break;
      }
      case op_constant_long: {
        push(chunk_->read_constant(read_uinteger(ip_, 3)));
        break;
      }
      case op_nil: push(lox_value::makeNil()); break;
      case op_true: push(lox_value::makeBool(true)); break;
      case op_false: push(lox_value::makeBool(false)); break;
      case op_equal:
        stack_top_[-2] = lox_value::makeBool(stack_top_[-2] == stack_top_[-1]);
        stack_top_--;
        break;
      case op_not_equal:
        stack_top_[-2] = lox_value::makeBool(stack_top_[-2] != stack_top_[-1]);
        stack_top_--;
        break;
      case op_greater:
        stack_top_[-2] = stack_top_[-2] > stack_top_[-1];
        stack_top_--;
        break;
      case op_greater_equal:
        stack_top_[-2] = stack_top_[-2] >= stack_top_[-1];
        stack_top_--;
        break;
      case op_less:
        BINARY_OP(<, stack_top_);
        break;
      case op_less_equal:
        stack_top_[-2] = stack_top_[-2] <= stack_top_[-1];
        stack_top_--;
        break;
      case op_add:
        BINARY_OP(+, stack_top_);
        break;
      case op_sub:
        BINARY_OP(-, stack_top_);
        break;
      case op_mul:
        BINARY_OP(*, stack_top_);
        break;
      case op_div:
        BINARY_OP(/, stack_top_);
        break;
      case op_not:
        stack_top_[-1] = !stack_top_[-1];
        break;
      case op_negate:
        if (!stack_top_[-1].isNumber()) {
          runtime_error("Operand must be a number.");
          return interpret_runtime_error;
        }
        stack_top_[-1] = -stack_top_[-1];
        break;
      case op_return: {
        auto c = pop();
        std::cout << c.getTypeAsString() << ": (" << c.getValueAsString() << ")\n";
        return interpret_ok;
      }
    }
  }
}

void vm::freeVM() {
  auto* obj = objsHead;
  while (obj != nullptr) {
    auto* next = obj->next;
    switch (obj->type) {
      case ObjType::STRING:
        lox_obj_string::free_string(obj);
        break;
      default: break;
    }
    obj = next;
  }
  objsHead = nullptr;
}

void vm::runtime_error(const std::string_view message) {
  std::cerr << message << "\n";
  size_t instruction = ip_ - chunk_->data_.data() - 1;
  size_t line = chunk_->get_line(instruction);
  std::cerr << "[line " << line << "] in script\n";
  stack_top_ = stack_;
}


#undef BINARY_OP