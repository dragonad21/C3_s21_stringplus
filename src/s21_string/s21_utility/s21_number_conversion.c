#include "s21_number_conversion.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "s21_string.h"

// ============================================================================
//                      Start internal implementation
// ============================================================================

typedef struct sfloat_repr {
  bool is_negative;
  bool is_valid_value;
  uint8_t whole_mantis;
  uint64_t frac_mantis;
  int exp;
} sfloat_repr_t;

static inline void swap_chars(char* lhs, char* rhs) {
  char temp = *lhs;
  *lhs = *rhs;
  *rhs = temp;
}

static inline void s21_reverse_string(char* str, s21_size length) {
  if (!str || length <= 0) return;

  for (s21_size start = 0, end = length - 1; start < end; start++, end--) {
    swap_chars(str + start, str + end);
  }
}

static inline s21_size append_string_back(char* dest, const char* src) {
  const s21_size size = s21_strlen(src);

  s21_strncpy(dest, src, size);
  return size;
}

static inline s21_size append_string_front(char* dest, const char* src) {
  const s21_size dest_size = s21_strlen(dest);
  const s21_size src_size = s21_strlen(src);

  s21_memmove(dest + src_size, dest, dest_size);
  s21_memcpy(dest, src, src_size);
  return dest_size + src_size;
}

static s21_size s21_uint_to_string_impl(char* buffer, unsigned long long value,
                                        s21_size base, bool is_uppercase,
                                        s21_size precision) {
  if (!buffer || base < 2 || base > 16) return 0u;

  s21_size index = 0;

  while (value) {
    const int digit = value % base;
    if (digit < 10) {
      buffer[index++] = '0' + digit;
    } else {
      const char c = (is_uppercase) ? 'A' : 'a';
      buffer[index++] = c + (digit - 10);
    }
    value /= base;
  }
  while (index < precision) {
    buffer[index++] = '0';
  }

  s21_reverse_string(buffer, index);
  return index;
}

static void normalize_scientific_form(long double* value,
                                      sfloat_repr_t* float_rep) {
  if (!value || !float_rep) return;

  float_rep->is_negative = signbit(*value);
  if (float_rep->is_negative) {
    *value = -(*value);
  }

  float_rep->is_valid_value = !(isinf(*value) || isnan(*value));
  if (!float_rep->is_valid_value) {
    *value = 0.0L;
  }

  while (*value >= 10.0) {
    *value /= 10.0;
    ++float_rep->exp;
  }
  while (*value < 1.0 && *value > 0.0) {
    *value *= 10.0;
    --float_rep->exp;
  }
}

static void normalized_value_to_scientific(long double value,
                                           s21_size* precision,
                                           sfloat_repr_t* scientific_float) {
  if (!scientific_float || !precision) return;

  *precision = (*precision > 18) ? 18 : *precision;

  const long double scale_factor =
      powl(10.0L, (long double)(*precision));  // for fracral part of mantic
  const long double full_scale_factor =
      scale_factor * 10;  // with whole part of mantic
  const long double raw_decimal_mantis = value * scale_factor + 0.5L;

  uint64_t decimal_mantis = (uint64_t)raw_decimal_mantis;
  if (decimal_mantis >= (uint64_t)full_scale_factor) {
    decimal_mantis /= 10;
    ++scientific_float->exp;
  }

  scientific_float->whole_mantis =
      (uint8_t)(decimal_mantis / (uint64_t)scale_factor);
  scientific_float->frac_mantis = decimal_mantis % (uint64_t)scale_factor;
}

static sfloat_repr_t s21_float_to_scientific(long double value,
                                             s21_size* precision,
                                             bool* is_valid_value) {
  sfloat_repr_t ret = {0};

  normalize_scientific_form(&value, &ret);
  if (is_valid_value) {
    *is_valid_value = ret.is_valid_value;
  }
  if (ret.is_valid_value) {
    normalized_value_to_scientific(value, precision, &ret);
  }
  return ret;
}

static s21_size apply_precision(char* buffer, s21_size size,
                                s21_size precision) {
  if (precision <= size) {
    return size;
  }

  s21_size diff = precision - size;
  s21_memmove(buffer + diff, buffer, size);
  for (s21_size i = 0; i < diff; ++i) {
    buffer[i] = '0';
  }
  return precision;
}

static s21_size s21_trim_trailing_zeros(uint64_t* value) {
  if (!value) return 0u;

  s21_size count = 0;
  while (*value > 0 && (*value % 10 == 0)) {
    *value /= 10;
    ++count;
  }
  return count;
}

static s21_size format_float_scientific(char* buffer, sfloat_repr_t* repr,
                                        const float_config_t* cfg) {
  if (!buffer || !repr || !cfg) return 0u;

  char* out = buffer;

  if (cfg->trim_zeros) s21_trim_trailing_zeros(&repr->frac_mantis);

  // Whole part of mantis
  if (repr->is_negative) out += append_string_back(out, "-");
  out += s21_uint_to_string(out, repr->whole_mantis, 10u, false, 1u);

  // Fractional part of mantis
  const bool show_precision = cfg->precision > 0 && cfg->show_precision;
  const uint64_t frac_part = repr->frac_mantis;
  if (cfg->has_point || frac_part || show_precision)
    out += append_string_back(out, ".");

  s21_size size_frac = 0;
  if (frac_part) size_frac = s21_uint_to_string(out, frac_part, 10u, false, 1u);

  if (show_precision)
    out += apply_precision(out, size_frac, (s21_size)cfg->precision);
  else
    out += size_frac;

  // Exponent part
  out += append_string_back(out, cfg->is_uppercase ? "E" : "e");
  if (repr->exp < 0)
    out += append_string_back(out, "-");
  else
    out += append_string_back(out, "+");

  const uint32_t abs_exp =
      (repr->exp < 0) ? (uint32_t)-repr->exp : (uint32_t)repr->exp;
  if (abs_exp < 10) out += append_string_back(out, "0");
  out += s21_uint_to_string(out, abs_exp, 10u, false, 1u);
  return (s21_size)(out - buffer);
}

static s21_size format_float_special(char* buffer, long double value,
                                     bool is_uppercase) {
  s21_size size = 0u;
  if (isnan(value) || isinf(value)) {
    if (signbit(value)) {
      size += append_string_back(buffer, "-");
    }
    if (isnan(value)) {
      size += append_string_back(buffer + size, (is_uppercase) ? "NAN" : "nan");
    } else {
      size += append_string_back(buffer + size, (is_uppercase) ? "INF" : "inf");
    }
  }
  return size;
}

static void decomposition_float_number(long double value, s21_size precision,
                                       uint64_t* whole, uint64_t* frac) {
  if (!whole || !frac) return;

  *whole = (uint64_t)value;

  const long double frac_part = value - (long double)*whole;
  const long double scale_factor = powl(10.0L, (long double)(precision));
  const long double raw_decimal_mantis = frac_part * scale_factor + 0.5L;
  *frac = (uint64_t)raw_decimal_mantis;

  if (*frac >= (uint64_t)scale_factor) {
    *whole += *frac / (uint64_t)scale_factor;
    *frac %= (uint64_t)scale_factor;
  }
}

// ============================================================================
//                      End internal implementation
// ============================================================================

s21_size s21_int_to_string(char* buffer, long long value, s21_size base,
                           s21_size precision) {
  const bool is_negative_value = (value < 0);
  const unsigned long long abs_value = (is_negative_value) ? -value : value;
  s21_size size =
      s21_uint_to_string_impl(buffer, abs_value, base, false, precision);

  if (is_negative_value) {
    size = append_string_front(buffer, "-");
  }
  return size;
}

s21_size s21_uint_to_string(char* buffer, unsigned long long value,
                            s21_size base, bool is_uppercase,
                            s21_size precision) {
  return s21_uint_to_string_impl(buffer, value, base, is_uppercase, precision);
}

s21_size s21_octal_to_string(char* buffer, unsigned long long value,
                             bool is_uppercase, bool need_prefix,
                             s21_size precision) {
  s21_size size =
      s21_uint_to_string_impl(buffer, value, 8u, is_uppercase, precision);

  const bool starts_with_zero = (size > 0 && buffer[0] == '0');
  if (need_prefix && !starts_with_zero) {
    size = append_string_front(buffer, "0");
  }
  return size;
}

s21_size s21_hex_to_string(char* buffer, unsigned long long value,
                           bool is_uppercase, bool need_prefix,
                           s21_size precision) {
  const bool is_zero_value = (value == 0);
  const char* prefix = (is_uppercase) ? "0X" : "0x";
  s21_size size =
      s21_uint_to_string_impl(buffer, value, 16u, is_uppercase, precision);

  if (need_prefix && !is_zero_value) {
    size = append_string_front(buffer, prefix);
  }
  return size;
}

s21_size s21_float_to_string(char* buffer, long double value,
                             const float_config_t* cfg) {
  if (!buffer) return 0u;

  char* output = buffer;
  s21_size precision = (cfg->precision > 18u) ? 18u : cfg->precision;

  s21_size size = format_float_special(output, value, cfg->is_uppercase);
  output += size;
  if (size == 0u) {
    if (signbit(value)) {
      value = -value;
      output += append_string_back(output, "-");
    }

    uint64_t whole_part = 0u, frac_part = 0u;
    decomposition_float_number(value, precision, &whole_part, &frac_part);

    output += s21_uint_to_string(output, whole_part, 10u, false, 1u);

    const bool disp_precision = cfg->precision > 0 && cfg->show_precision;
    if (cfg->has_point || disp_precision || frac_part) {
      output += append_string_back(output, ".");
    }
    if (cfg->trim_zeros) {
      s21_size count_trim_zeros = s21_trim_trailing_zeros(&frac_part);
      precision = (precision > count_trim_zeros) ? precision - count_trim_zeros
                                                 : precision;
    }

    s21_size size_frac = 0;
    if (frac_part || disp_precision) {
      if (frac_part)
        size_frac = s21_uint_to_string(output, frac_part, 10u, false, 1u);
      output += apply_precision(output, size_frac, precision);
    }
    output += append_string_back(output, "\0");
  }
  return (s21_size)(output - buffer);
}

s21_size s21_sfloat_to_string(char* buffer, long double value,
                              const float_config_t* cfg) {
  s21_size precision = cfg->precision;
  bool is_valid_value = true;
  sfloat_repr_t scientific =
      s21_float_to_scientific(value, &precision, &is_valid_value);
  s21_size size = 0u;
  if (is_valid_value) {
    size += format_float_scientific(buffer, &scientific, cfg);
  } else {
    size += format_float_special(buffer, value, cfg->is_uppercase);
  }
  return size;
}

int s21_get_exponent(long double value, s21_size precision,
                     bool* is_valid_value) {
  sfloat_repr_t representation =
      s21_float_to_scientific(value, &precision, is_valid_value);
  return representation.exp;
}