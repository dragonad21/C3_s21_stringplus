#ifndef S21_NUMBER_CONVERSION_H
#define S21_NUMBER_CONVERSION_H

#include <stdbool.h>

#include "s21_string.h"

typedef struct float_config {
  s21_size precision;
  bool is_uppercase;
  bool has_point;
  bool show_precision;
  bool trim_zeros;
} float_config_t;

s21_size s21_int_to_string(char* buffer, long long value, s21_size base,
                           s21_size precision);

s21_size s21_uint_to_string(char* buffer, unsigned long long value,
                            s21_size base, bool is_uppercase,
                            s21_size precision);

s21_size s21_octal_to_string(char* buffer, unsigned long long value,
                             bool is_uppercase, bool need_prefix,
                             s21_size precision);

s21_size s21_hex_to_string(char* buffer, unsigned long long value,
                           bool is_uppercase, bool need_prefix,
                           s21_size precision);

s21_size s21_float_to_string(char* buffer, long double value,
                             const float_config_t* cfg);

s21_size s21_sfloat_to_string(char* buffer, long double value,
                              const float_config_t* cfg);

int s21_get_exponent(long double value, s21_size precision,
                     bool* is_valid_value);

#endif  // S21_NUMBER_CONVERSION_H
