#pragma once

#include "common.h"

class lox_value {
  double value_;
public:
  lox_value();
  lox_value(double value);

  double get_double() const;
  void set_double(double value);

  lox_value operator-() const;
  lox_value operator+(const lox_value & pop) const;
  lox_value operator-(const lox_value & pop) const;
  lox_value operator*(const lox_value & pop) const;
  lox_value operator/(const lox_value & pop) const;

  friend std::ostream& operator<<(std::ostream& ofs, const lox_value& value);
};