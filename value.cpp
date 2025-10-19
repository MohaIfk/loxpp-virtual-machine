#include "value.h"

lox_value::lox_value() : value_(0) {}

lox_value::lox_value(const double lox_value) : value_(lox_value) {}

double lox_value::get_double() const {
  return value_;
}

void lox_value::set_double(const double lox_value) {
  value_ = lox_value;
}

lox_value lox_value::operator-() const {
  return lox_value(-get_double());
}

lox_value lox_value::operator+(const lox_value & pop) const {
  return lox_value(get_double() + pop.get_double());
}

lox_value lox_value::operator-(const lox_value & pop) const {
  return lox_value(get_double() - pop.get_double());
}

lox_value lox_value::operator*(const lox_value & pop) const {
  return lox_value(get_double() * pop.get_double());
}

lox_value lox_value::operator/(const lox_value & pop) const {
  return lox_value(get_double() / pop.get_double());
}

std::ostream& operator<<(std::ostream& ofs, const lox_value& value) {
  ofs << value.value_;
  return ofs;
}
