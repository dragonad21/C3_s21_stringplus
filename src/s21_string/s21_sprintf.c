#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <wchar.h>

#include "s21_string.h"
#include "s21_string/s21_utility/s21_number_conversion.h"

// ============================================================================
//                   Defines and Constants
// ============================================================================
#define S21_BIT(N) (1 << N)
#define S21_DEFAULT_SCIENTIFIC_PRECISION 6
#define S21_PRECISION_NONE -1
#define S21_DEFAULT_PADDING_SYMBOL ' '
#define S21_NULL_STRING "(null)"

#ifdef S21_MAC_OS
#define S21_NIL_STRING "0x0"
#else
#define S21_NIL_STRING "(nil)"
#endif

// ============================================================================
//                   Internal Flag Implementation
// ============================================================================

typedef enum flag {
  S21_FLAG_NONE = S21_BIT(0),
  S21_FLAG_MINUS = S21_BIT(1),
  S21_FLAG_PLUS = S21_BIT(2),
  S21_FLAG_SPACE = S21_BIT(3),
  S21_FLAG_HASH = S21_BIT(4),
  S21_FLAG_ZERO = S21_BIT(5),
} flag_t;

// ============================================================================
//                   Struct Definitions
// ============================================================================

typedef struct {
  flag_t flags;
  s21_size width;
  int precision;
  char length;
  char specifier;
} format_spec_t;

typedef struct {
  char* ptr;
  s21_size size;
  bool is_special_value;
} format_value_t;

// ============================================================================
//                   Forward Declarations
// ============================================================================

// Internal Flag Implementation
static void s21_set_flag(flag_t* flags, flag_t set_flag);
static void s21_unset_flag(flag_t* flags, flag_t unset_flag);
static bool s21_is_flag_set(const flag_t* flags, flag_t check_flag);

// Struct Helper Functions
static format_spec_t make_empty_format_spec();
static format_value_t make_null_value();
static format_value_t make_value(char* ptr, s21_size size, bool is_spec_value);

// Character and Type Check Helpers
static int is_digit(char c);
static int is_length(char c);
static int is_flag(char c);
static bool is_width(const char fmt);
static bool is_precision(const char fmt);
static bool is_integer_specifire(char c);
static bool is_float_specifire(char c);
static bool is_specifier(char c);

// Format String Parsing
static const char* parse_flag(const char* fmt, format_spec_t* spec);
static const char* parse_width(const char* fmt, format_spec_t* spec,
                               va_list* args);
static const char* parse_precision(const char* fmt, format_spec_t* spec,
                                   va_list* args);
static const char* parse_length(const char* fmt, format_spec_t* spec);
static const char* parse_specifier(const char* fmt, format_spec_t* spec);
static const char* parse_format_spec(const char* fmt, format_spec_t* spec,
                                     va_list* args);

// Value Formatting Functions
static format_value_t format_value(char* buffer, format_spec_t* spec,
                                   va_list* args);
static format_value_t format_char(char* buffer, const format_spec_t* spec,
                                  va_list* args);
static format_value_t format_string(char* buffer, const format_spec_t* spec,
                                    va_list* args);
static format_value_t format_signed_integer(char* buffer,
                                            const format_spec_t* spec,
                                            va_list* args);
static format_value_t format_unsigned_integer(char* buffer,
                                              const format_spec_t* spec,
                                              va_list* args);
static format_value_t format_percent(char* buffer);
static format_value_t format_octal(char* buffer, const format_spec_t* spec,
                                   va_list* args);
static format_value_t format_hex(char* buffer, const format_spec_t* spec,
                                 va_list* args);
static format_value_t format_pointer(char* buffer, const format_spec_t* spec,
                                     va_list* args);
static format_value_t format_float(char* buffer, const format_spec_t* spec,
                                   va_list* args);
static format_value_t format_scientific(char* buffer, const format_spec_t* spec,
                                        va_list* args);
static format_value_t format_general(char* buffer, const format_spec_t* spec,
                                     va_list* args);

// Post-processing Helpers
static bool is_special_float(char* buffer, format_spec_t* spec);
static inline bool is_sign(char symbol);
static inline bool is_space(char symbol);
static bool find_prefix(char* buffer, const format_spec_t* spec,
                        s21_size* prefix_position, s21_size* prefix_size);

// Post-processing Functions
static void apply_width(format_value_t* value, format_spec_t* spec);
static void apply_sign(format_value_t* value, format_spec_t* spec);

// Utility Functions
static s21_size precision_to_size_t(int precision);
static s21_size wstrlen(const wchar_t* wchars, bool* ok);

// ============================================================================
//                   Internal Flag Implementation
// ============================================================================

static void s21_set_flag(flag_t* flags, flag_t set_flag) {
  if (!flags) return;
  *flags |= set_flag;
}

static void s21_unset_flag(flag_t* flags, flag_t unset_flag) {
  if (!flags) return;
  *flags &= (~unset_flag);
}

static bool s21_is_flag_set(const flag_t* flags, flag_t check_flag) {
  if (!flags) return false;
  return (*flags & check_flag);
}

// ============================================================================
//                   Struct Helper Functions
// ============================================================================

static format_spec_t make_empty_format_spec() {
  format_spec_t ret = {.flags = S21_FLAG_NONE,
                       .width = 0u,
                       .precision = S21_PRECISION_NONE,
                       .length = '\0',
                       .specifier = '\0'};
  return ret;
}

static format_value_t make_null_value() {
  format_value_t ret = {0};
  return ret;
}

static format_value_t make_value(char* ptr, s21_size size, bool is_spec_value) {
  format_value_t ret = {
      .ptr = ptr, .size = size, .is_special_value = is_spec_value};
  return ret;
}

// ============================================================================
//                   Character and Type Check Helpers
// ============================================================================

static int is_digit(char c) { return (c >= '0' && c <= '9'); }

static int is_length(char c) { return (c == 'h' || c == 'l' || c == 'L'); }

static int is_flag(char c) {
  return (c == '-' || c == '+' || c == ' ' || c == '#' || c == '0');
}

static bool is_width(const char fmt) { return fmt == '*' || is_digit(fmt); }

static bool is_precision(const char fmt) { return fmt == '.'; }

static bool is_integer_specifire(char c) {
  return (c == 'd' || c == 'o' || c == 'u' || c == 'x' || c == 'X');
}

static bool is_float_specifire(char c) {
  return (c == 'f' || c == 'F' || c == 'e' || c == 'E' || c == 'g' || c == 'G');
}

static bool is_specifier(char c) {
  return (c == 'c' || c == 's' || c == '%' || c == 'p' ||
          is_integer_specifire(c) || is_float_specifire(c));
}

// ============================================================================
//                   Format String Parsing
// ============================================================================

static const char* parse_flag(const char* fmt, format_spec_t* spec) {
  if (!fmt || !spec) return fmt;

  bool flag_found = true;

  if (*fmt == '#') {
    s21_set_flag(&spec->flags, S21_FLAG_HASH);
  } else if (*fmt == '0') {
    if (!s21_is_flag_set(&spec->flags, S21_FLAG_MINUS)) {
      s21_set_flag(&spec->flags, S21_FLAG_ZERO);
    }
  } else if (*fmt == '-') {
    s21_set_flag(&spec->flags, S21_FLAG_MINUS);
    s21_unset_flag(&spec->flags, S21_FLAG_ZERO);
  } else if (*fmt == ' ') {
    s21_set_flag(&spec->flags, S21_FLAG_SPACE);
  } else if (*fmt == '+') {
    s21_set_flag(&spec->flags, S21_FLAG_PLUS);
  } else {
    flag_found = false;
  }

  if (flag_found) {
    fmt++;
  }
  return fmt;
}

static const char* parse_width(const char* fmt, format_spec_t* spec,
                               va_list* args) {
  if (!fmt || !spec || !args) return fmt;

  if (*fmt == '*' && spec->width == 0 &&
      spec->precision == S21_PRECISION_NONE) {
    const int width = va_arg(*args, int);
    if (width >= 0) {
      spec->width = width;
    } else {
      s21_set_flag(&spec->flags, S21_FLAG_MINUS);
      spec->width = -width;
    }
    fmt++;
  } else {
    spec->width = 0;
    while (is_digit(*fmt)) {
      spec->width = spec->width * 10 + (*fmt - '0');
      fmt++;
    }
  }
  return fmt;
}

static const char* parse_precision(const char* fmt, format_spec_t* spec,
                                   va_list* args) {
  if (!fmt || !spec || !args || !is_precision(*fmt)) return fmt;

  spec->precision = 0;
  ++fmt;

  if (*fmt == '*') {
    const int precision = va_arg(*args, int);
    spec->precision = (precision >= 0) ? precision : 0;
    ++fmt;
  } else {
    while (is_digit(*fmt)) {
      spec->precision = spec->precision * 10 + (*fmt - '0');
      ++fmt;
    }
  }
  return fmt;
}

static const char* parse_length(const char* fmt, format_spec_t* spec) {
  if (!fmt || !spec) return fmt;

  spec->length = *fmt;
  return ++fmt;
}

static const char* parse_specifier(const char* fmt, format_spec_t* spec) {
  if (!fmt || !spec) return fmt;

  spec->specifier = *fmt;
  return ++fmt;
}

static const char* parse_format_spec(const char* fmt, format_spec_t* spec,
                                     va_list* args) {
  if (!fmt || !spec || !args) return fmt;

  bool do_while = true;

  while (*fmt != '\0' && do_while) {
    const char* last_fmt = fmt;
    if (is_specifier(*fmt)) {
      fmt = parse_specifier(fmt, spec);
      do_while = false;
    } else if (is_flag(*fmt)) {
      fmt = parse_flag(fmt, spec);
    } else if (is_width(*fmt)) {
      fmt = parse_width(fmt, spec, args);
    } else if (is_precision(*fmt)) {
      fmt = parse_precision(fmt, spec, args);
    } else if (is_length(*fmt)) {
      fmt = parse_length(fmt, spec);
    }
    if (last_fmt == fmt) {
      do_while = false;
    }
  }
  return fmt;
}

// ============================================================================
//                   Value Formatting Functions
// ============================================================================

static format_value_t format_value(char* buffer, format_spec_t* spec,
                                   va_list* args) {
  if (!buffer || !spec) return make_null_value();

  format_value_t ret = make_null_value();
  if (spec->specifier == 'c') {
    ret = format_char(buffer, spec, args);
  } else if (spec->specifier == 's') {
    ret = format_string(buffer, spec, args);
  } else if (spec->specifier == 'd') {
    ret = format_signed_integer(buffer, spec, args);
  } else if (spec->specifier == 'u') {
    ret = format_unsigned_integer(buffer, spec, args);
  } else if (spec->specifier == 'f' || spec->specifier == 'F') {
    ret = format_float(buffer, spec, args);
  } else if (spec->specifier == 'e' || spec->specifier == 'E') {
    ret = format_scientific(buffer, spec, args);
  } else if (spec->specifier == 'g' || spec->specifier == 'G') {
    ret = format_general(buffer, spec, args);
  } else if (spec->specifier == 'x' || spec->specifier == 'X') {
    ret = format_hex(buffer, spec, args);
  } else if (spec->specifier == 'o') {
    ret = format_octal(buffer, spec, args);
  } else if (spec->specifier == 'p') {
    ret = format_pointer(buffer, spec, args);
  } else if (spec->specifier == '%') {
    ret = format_percent(buffer);
  }

  if (ret.ptr) {
    s21_memcpy(ret.ptr + ret.size, "\0", 1u);
  }
  return ret;
}

static format_value_t format_char(char* buffer, const format_spec_t* spec,
                                  va_list* args) {
  if (!buffer || !spec || !args) return make_null_value();

  bool ok = true;
  s21_size size = 0;

  if (spec->length == '\0') {
    buffer[0] = (unsigned char)va_arg(*args, int);
    size = 1;
  } else if (spec->length == 'l') {
    mbstate_t ps = {0};
    const wint_t arg = (wint_t)va_arg(*args, wint_t);
    const size_t nb_bytes = wcrtomb(buffer, arg, &ps);

    ok = (nb_bytes != (size_t)-1);
    size = (nb_bytes != (size_t)-1) ? (s21_size)nb_bytes : 0u;
  } else {
    ok = false;
  }

  return (ok) ? make_value(buffer, size, false) : make_null_value();
}

static format_value_t format_string(char* buffer, const format_spec_t* spec,
                                    va_list* args) {
  if (!buffer || !spec || !args) return make_null_value();

  const s21_size precision =
      (spec->precision >= 0) ? (s21_size)spec->precision : (s21_size)-1;
  bool ok = true;
  s21_size len = 0;

  const void* arg = NULL;
  if (spec->length == '\0') {
    arg = (const char*)va_arg(*args, const char*);
    len = (arg) ? s21_strlen((const char*)arg) : s21_strlen(S21_NULL_STRING);
  } else if (spec->length == 'l') {
    arg = (const wchar_t*)va_arg(*args, wchar_t*);
    len =
        (arg) ? wstrlen((const wchar_t*)arg, &ok) : s21_strlen(S21_NULL_STRING);
  } else {
    ok = false;
  }

  s21_size size = 0u;
  if (ok && !arg) {
    size = (len < precision) ? len : 0u;
    s21_memcpy(buffer, S21_NULL_STRING, size);
  } else if (ok && arg && spec->length == '\0') {
    size = (len < precision) ? len : precision;
    s21_memcpy(buffer, (const char*)arg, size);
  } else if (ok && arg && spec->length == 'l') {
    mbstate_t ps = {0};
    const s21_size max_size = (len < precision) ? len : precision;
    const wchar_t* ptr = (const wchar_t*)arg;
    const size_t nb_bytes = wcsrtombs(buffer, &ptr, max_size, &ps);

    size = (nb_bytes != (size_t)-1) ? nb_bytes : 0u;
    ok = (nb_bytes != (size_t)-1);
  }

  return (ok) ? make_value(buffer, size, false) : make_null_value();
}

static format_value_t format_signed_integer(char* buffer,
                                            const format_spec_t* spec,
                                            va_list* args) {
  if (!buffer || !spec) return make_null_value();

  bool ok = true;
  long long value = 0;

  if (spec->length == '\0') {
    value = (int)va_arg(*args, int);
  } else if (spec->length == 'h') {
    value = (short int)va_arg(*args, int);
  } else if (spec->length == 'l') {
    value = (long int)va_arg(*args, long int);
  } else {
    ok = false;
  }

  s21_size size = 0;
  if (ok) {
    const s21_size precision = precision_to_size_t(spec->precision);
    size = s21_int_to_string(buffer, value, 10, precision);
  }
  return (ok) ? make_value(buffer, size, false) : make_null_value();
}

static format_value_t format_unsigned_integer(char* buffer,
                                              const format_spec_t* spec,
                                              va_list* args) {
  if (!buffer || !spec) return make_null_value();

  bool ok = true;
  unsigned long long value = 0;

  if (spec->length == '\0') {
    value = (unsigned int)va_arg(*args, unsigned int);
  } else if (spec->length == 'h') {
    value = (unsigned short int)va_arg(*args, unsigned int);
  } else if (spec->length == 'l') {
    value = (unsigned long int)va_arg(*args, unsigned long int);
  } else {
    ok = false;
  }

  s21_size size = 0;
  if (ok) {
    const s21_size precision = precision_to_size_t(spec->precision);
    size = s21_uint_to_string(buffer, value, 10, false, precision);
  }

  return (ok) ? make_value(buffer, size, false) : make_null_value();
}

static format_value_t format_percent(char* buffer) {
  if (!buffer) return make_null_value();

  s21_memcpy(buffer, "%", 1);
  return make_value(buffer, 1u, false);
}

static format_value_t format_octal(char* buffer, const format_spec_t* spec,
                                   va_list* args) {
  if (!buffer || !spec || !args) return make_null_value();

  bool ok = true;
  unsigned long long value = 0;

  if (spec->length == '\0') {
    value = (unsigned int)va_arg(*args, unsigned int);
  } else if (spec->length == 'h') {
    value = (unsigned short int)va_arg(*args, unsigned int);
  } else if (spec->length == 'l') {
    value = (unsigned long int)va_arg(*args, unsigned long int);
  } else {
    ok = false;
  }

  s21_size size = 0;
  if (ok) {
    const bool need_prefix = (s21_is_flag_set(&spec->flags, S21_FLAG_HASH));
    const s21_size precision = precision_to_size_t(spec->precision);
    size = s21_octal_to_string(buffer, value, false, need_prefix, precision);
  }

  return (ok) ? make_value(buffer, size, false) : make_null_value();
}

static format_value_t format_hex(char* buffer, const format_spec_t* spec,
                                 va_list* args) {
  if (!buffer || !spec || !args) return make_null_value();

  bool ok = true;
  unsigned long long value = 0;

  if (spec->length == '\0') {
    value = (unsigned int)va_arg(*args, unsigned int);
  } else if (spec->length == 'h') {
    value = (unsigned short int)va_arg(*args, unsigned int);
  } else if (spec->length == 'l') {
    value = (unsigned long int)va_arg(*args, unsigned long int);
  } else {
    ok = false;
  }

  s21_size size = 0;
  if (ok) {
    const bool is_upper = (spec->specifier == 'X');
    const bool need_prefix = (s21_is_flag_set(&spec->flags, S21_FLAG_HASH));
    const s21_size precision = precision_to_size_t(spec->precision);
    size = s21_hex_to_string(buffer, value, is_upper, need_prefix, precision);
  }

  return (ok) ? make_value(buffer, size, false) : make_null_value();
}

static format_value_t format_pointer(char* buffer, const format_spec_t* spec,
                                     va_list* args) {
  if (!buffer || !spec || !args) return make_null_value();

  const bool ok = (spec->length == '\0');
  s21_size size = 0;
  bool is_special_value = false;

  if (ok) {
    const uintptr_t ptr = (uintptr_t)va_arg(*args, void*);
    unsigned long long value = (unsigned long long)ptr;

    if (value != 0) {
      size = s21_hex_to_string(buffer, value, false, true, 0u);
    } else {
      size = s21_strlen(S21_NIL_STRING);
      s21_memcpy(buffer, S21_NIL_STRING, size);
    }
  }

  return (ok) ? make_value(buffer, size, is_special_value) : make_null_value();
}

static format_value_t format_float(char* buffer, const format_spec_t* spec,
                                   va_list* args) {
  if (!buffer || !spec || !args) return make_null_value();

  bool ok = true;
  long double value = 0.0L;

  if (spec->length == '\0' || spec->length == 'l') {
    value = (double)va_arg(*args, double);
  } else if (spec->length == 'L') {
    value = (long double)va_arg(*args, long double);
  } else {
    ok = false;
  }

  s21_size size = 0;
  if (ok) {
    const float_config_t settings = {
        .precision = (spec->precision < 0) ? S21_DEFAULT_SCIENTIFIC_PRECISION
                                           : (s21_size)spec->precision,
        .is_uppercase = (spec->specifier == 'F'),
        .has_point = (s21_is_flag_set(&spec->flags, S21_FLAG_HASH)),
        .show_precision = true};
    size = s21_float_to_string(buffer, value, &settings);
  }

  return (ok) ? make_value(buffer, size, false)
              : make_null_value();  // FIXME: add flag is_spec_value
}

static format_value_t format_scientific(char* buffer, const format_spec_t* spec,
                                        va_list* args) {
  if (!buffer || !spec || !args) return make_null_value();

  bool ok = true;
  long double value = 0.0;

  if (spec->length == '\0' || spec->length == 'l') {
    value = (double)va_arg(*args, double);
  } else if (spec->length == 'L') {
    value = (long double)va_arg(*args, long double);
  } else {
    ok = false;
  }

  s21_size size = 0;
  if (ok) {
    const float_config_t settings = {
        .precision = (spec->precision < 0) ? S21_DEFAULT_SCIENTIFIC_PRECISION
                                           : (s21_size)spec->precision,
        .is_uppercase = (spec->specifier == 'E'),
        .has_point = s21_is_flag_set(&spec->flags, S21_FLAG_HASH),
        .show_precision = true};
    size = s21_sfloat_to_string(buffer, value, &settings);
  }

  return (ok) ? make_value(buffer, size, false)
              : make_null_value();  // FIXME: add flag is_spec_value
}

static format_value_t format_general(char* buffer, const format_spec_t* spec,
                                     va_list* args) {
  if (!buffer || !spec || !args) return make_null_value();

  bool ok = true;
  long double value = 0.0;

  if (spec->length == '\0' || spec->length == 'l') {
    value = (double)va_arg(*args, double);
  } else if (spec->length == 'L') {
    value = (long double)va_arg(*args, long double);
  } else {
    ok = false;
  }

  s21_size size = 0;
  if (ok) {
    s21_size precision = (spec->precision < 0)
                             ? S21_DEFAULT_SCIENTIFIC_PRECISION
                             : (s21_size)spec->precision;
    if (precision == 0u) {
      precision = 1u;
    }
    const s21_size exp_precision = precision - 1;
    const bool is_set_hash = s21_is_flag_set(&spec->flags, S21_FLAG_HASH);
    float_config_t settings = {.is_uppercase = (spec->specifier == 'G'),
                               .has_point = is_set_hash,
                               .show_precision = is_set_hash,
                               .trim_zeros = !is_set_hash};
    const int exponent = s21_get_exponent(value, exp_precision, NULL);

    if (exponent < -4 || exponent >= (int)precision) {
      settings.precision = exp_precision;
      size = s21_sfloat_to_string(buffer, value, &settings);
    } else {
      settings.precision = (int)precision - (exponent + 1);
      size = s21_float_to_string(buffer, value, &settings);
    }
  }

  return (ok) ? make_value(buffer, size, false)
              : make_null_value();  // FIXME: add flag is_spec_value
}

// ============================================================================
//                   Post-processing Helpers
// ============================================================================

static bool is_special_float(char* buffer, format_spec_t* spec) {
  return is_float_specifire(spec->specifier) &&
         (s21_strstr(buffer, "nan") || s21_strstr(buffer, "NAN") ||
          s21_strstr(buffer, "inf") || s21_strstr(buffer, "INF"));
}

static inline bool is_sign(char symbol) {
  return symbol == '-' || symbol == '+';
}

static inline bool is_space(char symbol) { return symbol == ' '; }

static bool find_prefix(char* buffer, const format_spec_t* spec,
                        s21_size* prefix_position, s21_size* prefix_size) {
  if (!spec || !prefix_position || !prefix_size) return false;

  if (s21_is_flag_set(&spec->flags, S21_FLAG_ZERO) &&
      (is_integer_specifire(spec->specifier) ||
       is_float_specifire(spec->specifier))) {
    if (is_sign(buffer[0]) || is_space(buffer[0])) {
      *prefix_position = 0u;
      *prefix_size = 1u;
    } else if (s21_is_flag_set(&spec->flags, S21_FLAG_HASH) &&
               (spec->specifier == 'x' || spec->specifier == 'X')) {
      if (buffer[0] == '0' && (buffer[1] == 'x' || buffer[1] == 'X')) {
        *prefix_position = 0u;
        *prefix_size = 2u;
      }
    }
  }
  return *prefix_size;
}

// ============================================================================
//                   Post-processing Functions
// ============================================================================

static void apply_width(format_value_t* value, format_spec_t* spec) {
  if (!value || !value->ptr || !spec) return;

  if (spec->width > value->size) {
    const s21_size padding_size = spec->width - value->size;
    char padding_symbol = S21_DEFAULT_PADDING_SYMBOL;
    s21_size prefix_position = (s21_size)-1;
    s21_size prefix_size = 0u;
    const bool need_move_prefix =
        find_prefix(value->ptr, spec, &prefix_position, &prefix_size);

    if (s21_is_flag_set(&spec->flags, S21_FLAG_ZERO) &&
        (is_integer_specifire(spec->specifier) ||
         is_float_specifire(spec->specifier))) {
      if (!is_special_float(value->ptr, spec)) {
        padding_symbol = '0';
      }
    }

    if (s21_is_flag_set(&spec->flags, S21_FLAG_MINUS)) {
      s21_memset(value->ptr + value->size, ' ', padding_size);
      s21_memset(value->ptr + value->size + padding_size, '\0', 1);
    } else {
      s21_memmove(value->ptr + padding_size, value->ptr, value->size + 1);
      s21_memset(value->ptr, padding_symbol, padding_size);
      if (need_move_prefix && padding_symbol != ' ') {
        s21_memmove(value->ptr + prefix_position,
                    value->ptr + padding_size + prefix_position, prefix_size);
        s21_memset(value->ptr + padding_size + prefix_position, padding_symbol,
                   prefix_size);
      }
    }
    value->size = spec->width;
  }
}

static void apply_sign(format_value_t* value, format_spec_t* spec) {
  if (!value || !value->ptr || !spec) return;

  int is_negative = (value->ptr[0] == '-');
  int has_sign = (value->ptr[0] == '+' || value->ptr[0] == '-');

  if (!is_negative &&
      (spec->specifier == 'd' || is_float_specifire(spec->specifier))) {
    if (s21_is_flag_set(&spec->flags, S21_FLAG_PLUS) && !has_sign) {
      s21_memmove(value->ptr + 1, value->ptr, value->size);
      s21_memset(value->ptr, '+', 1u);
      ++value->size;
    } else if (s21_is_flag_set(&spec->flags, S21_FLAG_SPACE) && !has_sign &&
               !s21_is_flag_set(&spec->flags, S21_FLAG_PLUS)) {
      s21_memmove(value->ptr + 1, value->ptr, value->size);
      s21_memset(value->ptr, ' ', 1u);
      ++value->size;
    }
  }
}

// ============================================================================
//                   Utility Functions
// ============================================================================

static s21_size precision_to_size_t(int precision) {
  return (precision < 0) ? 1u : (s21_size)precision;
}

static s21_size wstrlen(const wchar_t* wchars, bool* ok) {
  mbstate_t ps = {0};
  const size_t count_bytes = wcsrtombs(NULL, &wchars, 0u, &ps);

  if (ok) {
    *ok = (count_bytes != (size_t)-1);
  }
  return (s21_size)count_bytes;
}

// ============================================================================
//                   Main s21_sprintf Function
// ============================================================================

int s21_sprintf(char* str, const char* format, ...) {
  if (!str || !format) return -1;

  va_list args;
  va_start(args, format);

  bool has_error = false;
  char* output = str;
  const char* curr_fmt = format;

  while (*curr_fmt != '\0' && !has_error) {
    if (*curr_fmt == '%') {
      format_spec_t spec = make_empty_format_spec();
      curr_fmt = parse_format_spec(curr_fmt + 1, &spec, &args);

      if (spec.specifier != '\0') {
        format_value_t value = format_value(output, &spec, &args);
        apply_sign(&value, &spec);
        apply_width(&value, &spec);
        output += value.size;
      } else {
        has_error = true;
      }
    } else {
      *output = *curr_fmt;
      ++output;
      ++curr_fmt;
    }
  }

  *output = '\0';
  va_end(args);
  return (!has_error) ? output - str : -1;
}