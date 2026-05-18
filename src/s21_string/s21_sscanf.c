#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>

#include "s21_string.h"

// --- TYPES DECLARATIONS ---

/// @brief Перечисление для хранения типа конвертации
/// @internal
typedef enum conversion_type {
  SPEC_INVALID = 0,  ///< Ошибка распознавания спецификатора
  SPEC_CHAR,       ///< %c - Character
  SPEC_STRING,     ///< %s - String of characters
  SPEC_INT_DEC,    ///< %d - Signed decimal integer
  SPEC_INT_U_DEC,  ///< %u - Unsigned decimal integer
  SPEC_INT_U_OCT,  ///< %o - Unsigned octal
  SPEC_INT_U_HEX,  ///< %x, %X - Unsigned hexadecimal integer (any letters)
  SPEC_INT,        ///< %i - Signed integer (may be dec, oct or hex)
  SPEC_FLOAT,      ///< %f/e/E/g/G - Decimal floating point or scientific
  SPEC_POINTER,    ///< %p - Pointer
  SPEC_COUNT,      ///< %n - Count of read characters
  SPEC_PERCENT     ///< %% - Percent symbol
} conversion_type_t;

/// @brief Перечисление для хранения модификаторов длины
/// @internal
typedef enum length_modifier {
  LEN_DEFAULT = 0,  ///< Отсутствие модификатора
  LEN_SHORT,        ///< Модификатор h
  LEN_LONG,         ///< Модификатор l
  LEN_LONG_DOUBLE   ///< Модификатор L
} length_modifier_t;

/// @brief Структура для хранения распознанного модификатора
/// @internal
typedef struct format_specifier {
  int is_suppressed;         ///< Подавление вывода (*)
  unsigned int width;        ///< Ширина спецификатора
  length_modifier_t length;  ///< Модификатор длины типа
  conversion_type_t specifier;  ///< Тип спецификатора конвертации
} format_specifier_t;

// --- ADDITIONAL FUNCS FORWARD DECLARATIONS ---

int skip_spaces(const char** str);

int s21_digittoint(int c);

int isprefixedxnum(const char* str);

// --- PARSING FUNCS FORWARD DECLARATIONS ---

int parse_assign_value(const char** str, const char* str_start,
                       format_specifier_t format_specifier, va_list* vars);

format_specifier_t parse_format_specifier(const char** format);

int parse_char(const char** str, format_specifier_t format_specifier,
               char* dest);

int parse_string(const char** str, format_specifier_t format_specifier,
                 char* dest);

int parse_int_dec(const char** str, format_specifier_t format_specifier,
                  void* dest);

int parse_int_u_dec(const char** str, format_specifier_t format_specifier,
                    void* dest);

int parse_int_u_oct(const char** str, format_specifier_t format_specifier,
                    void* dest);

int parse_int_u_hex(const char** str, format_specifier_t format_specifier,
                    void* dest);

int parse_int(const char** str, format_specifier_t format_specifier,
              void* dest);

int parse_float(const char** str, format_specifier_t format_specifier,
                void* dest);

int parse_pointer(const char** str, format_specifier_t format_specifier,
                  void** dest);

int parse_count(const char** str, const char* str_start, int* dest);

int parse_percent(const char** str);

// --- S21_SSCANF ---

/// @brief Функция s21_sscanf выполняет форматированное чтение данных из строки.
/// Считывает данные из строки str в соответствии с форматной строкой format и
/// записывает их в переменные, адреса которых переданы в виде аргументов (...).
/// @param str Указатель на строку, из которой осуществляется чтение.
/// @param format Указатель на форматную строку, определяющую, как данные должны
/// быть прочитаны.
/// @param ... Переменное количество аргументов, представляющих собой адреса
/// переменных, в которые будут записаны прочитанные данные.
/// @return Количество успешно присвоенных аргументов (переменных, в которые
/// было записано значение).
/// Возвращает -1, если не удалось выполнить ни одного присваивания и не было
/// успешного сопоставления даже для первого спецификатора (например, строка
/// закончилась сразу при ожидании первого аргумента).
int s21_sscanf(const char* str, const char* format, ...) {
  va_list vars;
  int assigned_count = 0;
  const char* str_start = str;

  va_start(vars, format);

  int stop = 0;
  while (*format && !stop) {
    if (!*str && !assigned_count) {
      assigned_count = -1;
      stop = 1;
    } else {
      if (*format == '%') {
        format++;
        format_specifier_t format_specifier = parse_format_specifier(&format);
        if (format_specifier.specifier != SPEC_INVALID) {
          int parse_result =
              parse_assign_value(&str, str_start, format_specifier, &vars);
          if (parse_result >= 0)
            assigned_count += parse_result;
          else
            stop = 1;
        } else {
          stop = 1;
        }
      } else if (isspace(*format)) {
        // пропускаем пробельные символы
        skip_spaces(&str);
        format++;
      } else {
        // "обычный" символ, просто сравниваем с str
        if (*str == *format) {
          str++;
          format++;
        } else {
          stop = 1;
        }
      }
    }
  }

  va_end(vars);

  return assigned_count;
}

// --- ADDITIONAL FUNCS DEFINITIONS ---

/// @brief Функция сдвигает переданный указатель на строку *str до первого
/// непробельного символа (т.е. пропускает все ведущие пробелы).
/// @param str указатель на указатель, который надо сдвинуть
/// @return Количество символов, на которое сдвинулся указатель.
/// @internal
int skip_spaces(const char** str) {
  int skipped = 0;
  while (isspace(**str)) {
    (*str)++;
    skipped++;
  }
  return skipped;
}

/// @brief Преобразует числовой символ в его целочисленное значение.
/// @details Символом может быть любая десятичная или шестнадцатеричная цифра. В
/// случае шестнадцатеричных символов значение не зависит от регистра.
/// @param c - числовой символ для преобразования
/// @return Всегда возвращает целое число в диапазоне от 0 до 15. Если заданный
/// символ не является цифрой, как определено в isxdigit, функция вернет 0.
int s21_digittoint(int c) {
  int result;
  if (c >= '0' && c <= '9') {
    result = c - '0';
  } else if (c >= 'a' && c <= 'f') {
    result = c - 'a' + 10;
  } else if (c >= 'A' && c <= 'F') {
    result = c - 'A' + 10;
  } else {
    result = 0;
  }
  return result;
}

/// @brief Функция определяет начинается ли строка с корректного
/// шестнадцатеричного числа с префиксом 0x или 0X
/// @param str - указатель на строку
/// @return 1 - если строка начинается с с корректного шестнадцатеричного числа
/// с префиксом.
/// @return 0 - иначе.
/// @internal
int isprefixedxnum(const char* str) {
  return str[0] == '0' && (str[1] == 'x' || str[1] == 'X') && isxdigit(str[2]);
}

// --- PARSING FUNCS DEFINITIONS ---

/// @brief Функция-диспетчер для парсинга значения по спецификатору.
/// Передает управление в соответствующую спецификатору функцию.
/// @note Ожидает валидный спецификатор (format_specifier.specifier !=
/// SPEC_INVALID)
/// @param str
/// @param format_specifier
/// @param vars
/// @return
/// -1 Ошибка парсинга
/// 0 Парсинг прошёл нормально, но присвоения не было (подавлено
/// модификатором *)
/// 1 Парсинг прошёл нормально, присовено значение одной переменной
/// @internal
int parse_assign_value(const char** str, const char* str_start,
                       format_specifier_t format_specifier, va_list* vars) {
  int result = 0;
  void* dest = S21_NULL;
  if (format_specifier.is_suppressed == 0) dest = va_arg(*vars, void*);
  switch (format_specifier.specifier) {
    case SPEC_CHAR:
      result = parse_char(str, format_specifier, (char*)dest);
      break;
    case SPEC_STRING:
      result = parse_string(str, format_specifier, (char*)dest);
      break;
    case SPEC_INT_DEC:
      result = parse_int_dec(str, format_specifier, dest);
      break;
    case SPEC_INT_U_DEC:
      result = parse_int_u_dec(str, format_specifier, dest);
      break;
    case SPEC_INT:
      result = parse_int(str, format_specifier, dest);
      break;
    case SPEC_INT_U_OCT:
      result = parse_int_u_oct(str, format_specifier, dest);
      break;
    case SPEC_INT_U_HEX:
      result = parse_int_u_hex(str, format_specifier, dest);
      break;
    case SPEC_FLOAT:
      result = parse_float(str, format_specifier, dest);
      break;
    case SPEC_POINTER:
      result = parse_pointer(str, format_specifier, (void**)dest);
      break;
    case SPEC_COUNT:
      result = parse_count(str, str_start, (int*)dest);
      break;
    case SPEC_PERCENT:
      result = parse_percent(str);
      break;
    case SPEC_INVALID:
      break;
  }
  return result;
}

/// @brief Функция пытается разобрать спецификатор для s21_sscanf в начале
/// переданной строки
/// @param format указатель на указатель на форматную строку, в начале которой
/// находится спецификатор, который надо распознать (без ведущего знака %).
/// Функция сдвигает указатель на форматную строку на следующий символ после
/// распознанного форматного спецификатора.
/// @return Структура sscanf_format_spec_t
/// @sa sscanf_format_spec_t
/// @internal
format_specifier_t parse_format_specifier(const char** format) {
  format_specifier_t result = {.is_suppressed = 0,
                               .width = 0,
                               .length = LEN_DEFAULT,
                               .specifier = SPEC_INVALID};

  // %[*][width][length]specifier`
  // пробуем найти *
  if (**format == '*') {
    result.is_suppressed = 1;
    (*format)++;
  }

  // пробуем парсить ширину
  if (isdigit(**format)) {
    parse_int_u_dec(format,
                    (format_specifier_t){.is_suppressed = 0,
                                         .length = LEN_DEFAULT,
                                         .width = 0,
                                         .specifier = SPEC_INT_U_DEC},
                    &result.width);
  }

  // пробуем найти модификатор длины
  switch (**format) {
    case 'h':
      result.length = LEN_SHORT;
      (*format)++;
      break;
    case 'l':
      result.length = LEN_LONG;
      (*format)++;
      break;
    case 'L':
      result.length = LEN_LONG_DOUBLE;
      (*format)++;
      break;
  }

  // определяем спецификатор
  switch (**format) {
    case 'c':
      result.specifier = SPEC_CHAR;  // %c - Character
      (*format)++;
      break;
    case 's':
      result.specifier = SPEC_STRING;  // %s - String of characters
      (*format)++;
      break;
    case 'd':
      result.specifier = SPEC_INT_DEC;  // %d - Signed decimal integer
      (*format)++;
      break;
    case 'u':
      result.specifier = SPEC_INT_U_DEC;  // %u - Unsigned decimal integer
      (*format)++;
      break;
    case 'i':
      result.specifier =
          SPEC_INT;  // %i - Signed integer (may be dec, oct or hex)
      (*format)++;
      break;
    case 'o':
      result.specifier = SPEC_INT_U_OCT;  // %o - Unsigned octal
      (*format)++;
      break;
    case 'x':
    case 'X':
      result.specifier = SPEC_INT_U_HEX;  // %x, %X - Unsigned hexadecimal
      // integer (any letters)
      (*format)++;
      break;
    case 'f':
    case 'e':
    case 'E':
    case 'g':
    case 'G':
      result.specifier =
          SPEC_FLOAT;  // %f/e/E/g/G - Decimal floating point or scientific
      (*format)++;
      break;
    case 'p':
      result.specifier = SPEC_POINTER;  // %p - Pointer
      (*format)++;
      break;
    case 'n':
      result.specifier = SPEC_COUNT;  // %n - Count of read characters
      (*format)++;
      break;
    case '%':
      result.specifier = SPEC_PERCENT;  // %% - Percent symbol
      result.is_suppressed = 1;
      (*format)++;
      break;
  }

  return result;
}

/// @brief Функция парсинга спецификатора %c
/// @param str
/// @param format_specifier
/// @param vars
/// @return -1 если парсинг не удался (только для случая, когда str пуст)
/// @return 0 успешный парсинг, но без присвоения (подавление)
/// @return 1 присвоено значение по одному указателю
/// @internal
int parse_char(const char** str, format_specifier_t format_specifier,
               char* dest) {
  int result = -1;
  if (format_specifier.width == 0) format_specifier.width = 1;

  while (**str != '\0' && format_specifier.width > 0) {
    result = 0;
    if (dest != S21_NULL) {
      *dest = **str;
      dest++;
      result = 1;
    }
    (*str)++;
    format_specifier.width--;
  }

  return result;
}

/// @brief Функция парсинга спецификатора %s. Парсит либо до нуль-терминатора,
/// либо до пробельного символа, либо максимальную ширину.
/// @param str
/// @param format_specifier
/// @param vars
/// @return -1 если парсинг не удался (str пуст или начинается с пробельного
/// символа)
/// @return 0 успешный парсинг, но без присвоения (подавление)
/// @return 1 присвоено значение по одному указателю
/// @internal
int parse_string(const char** str, format_specifier_t format_specifier,
                 char* dest) {
  skip_spaces(str);
  if (**str == '\0') return -1;

  int result = 0;
  int chars_to_read = format_specifier.width;

  while (**str != '\0' && !isspace(**str) &&
         (format_specifier.width == 0 || chars_to_read > 0)) {
    if (dest != S21_NULL) {
      *dest = **str;
      dest++;
      result = 1;
    }
    (*str)++;
    chars_to_read--;
  }
  if (dest != S21_NULL) *dest = '\0';

  return result;
}

/// @brief Функция парсинга %d
/// @param format_specifier - Структура форматного спецификатора
/// @param dest - Указатель на память, куда нужно записать значение (NULL, если
/// писать не надо)
/// @return -1 Если конвертация не удалась
/// @return 0 Если конвертация удалась, но присвоения не было (dest == NULL)
/// @return 1 Если конвертация удалась, и в dest присвоено значение
/// @internal
int parse_int_dec(const char** str, format_specifier_t format_specifier,
                  void* dest) {
  int result = -1;
  int sign = 1;
  long number = 0;

  skip_spaces(str);

  int chars_to_read = format_specifier.width;

  // пробуем прочитать знак
  if (**str == '+') {
    (*str)++;
    chars_to_read--;
  } else if (**str == '-') {
    sign = -1;
    (*str)++;
    chars_to_read--;
  }

  // пробуем читать число
  while (isdigit(**str) && (format_specifier.width == 0 || chars_to_read > 0)) {
    number = number * 10 + s21_digittoint(**str);
    (*str)++;
    chars_to_read--;
    result = 0;
  }

  number *= sign;

  if (dest != S21_NULL && result == 0) {
    if (format_specifier.length == LEN_DEFAULT)
      *(int*)dest = (int)number;
    else if (format_specifier.length == LEN_SHORT)
      *(short*)dest = (short)number;
    else if (format_specifier.length == LEN_LONG)
      *(long*)dest = (long)number;
    result = 1;
  }

  return result;
}

/// @brief Функция парсинга %u
/// @param str - Входная строка
/// @param format_specifier - Структура форматного спецификатора
/// @param dest - Указатель на память, куда нужно записать значение (NULL, если
/// писать не надо)
/// @return -1 Если конвертация не удалась
/// @return 0 Если конвертация удалась, но присвоения не было (dest == NULL)
/// @return 1 Если конвертация удалась, и в dest присвоено значение
/// @internal
int parse_int_u_dec(const char** str, format_specifier_t format_specifier,
                    void* dest) {
  int result = -1;
  unsigned long number = 0;

  skip_spaces(str);

  int chars_to_read = format_specifier.width;

  // пробуем прочитать знак
  if (**str == '+') {
    (*str)++;
    chars_to_read--;
  }

  while (isdigit(**str) && (format_specifier.width == 0 || chars_to_read > 0)) {
    number = number * 10 + s21_digittoint(**str);
    (*str)++;
    chars_to_read--;
    result = 0;
  }

  if (dest != S21_NULL && result == 0) {
    if (format_specifier.length == LEN_DEFAULT)
      *(unsigned*)dest = (unsigned)number;
    else if (format_specifier.length == LEN_SHORT)
      *(unsigned short*)dest = (unsigned short)number;
    else if (format_specifier.length == LEN_LONG)
      *(unsigned long*)dest = (unsigned long)number;
    result = 1;
  }

  return result;
}

/// @brief Функция парсинга спецификатора %o
/// Парсинг беззнаковых целых в восьмеричной записи.
/// @param str - Входная строка
/// @param format_specifier - Спефицикатор формата
/// @param dest - Указатель на память, куда нужно записать значение (NULL, если
/// писать не надо)
/// @return -1 Если конвертация не удалась
/// @return 0 Если конвертация удалась, но присвоения не было (dest == NULL)
/// @return 1 Если конвертация удалась, и в dest присвоено значение
/// @internal
int parse_int_u_oct(const char** str, format_specifier_t format_specifier,
                    void* dest) {
  int result = -1;
  unsigned long number = 0;
  int chars_to_read = format_specifier.width;

  skip_spaces(str);

  while (**str >= '0' && **str <= '7' &&
         (format_specifier.width == 0 || chars_to_read > 0)) {
    number = number * 8 + s21_digittoint(**str);
    (*str)++;
    chars_to_read--;
    result = 0;
  }

  if (dest != S21_NULL && result == 0) {
    if (format_specifier.length == LEN_DEFAULT)
      *(unsigned*)dest = (unsigned)number;
    else if (format_specifier.length == LEN_SHORT)
      *(unsigned short*)dest = (unsigned short)number;
    else if (format_specifier.length == LEN_LONG)
      *(unsigned long*)dest = (unsigned long)number;
    result = 1;
  }

  return result;
}

/// @brief Функция парсинга %x, %X
/// Парсинг беззнаковых шестнадцатеричных целых
/// @param str - Входная строка
/// @param format_specifier - Структура форматного спецификатора
/// @param dest - Указатель на память, куда нужно записать значение (NULL, если
/// писать не надо)
/// @return -1 Если конвертация не удалась
/// @return 0 Если конвертация удалась, но присвоения не было (dest == NULL)
/// @return 1 Если конвертация удалась, и в dest присвоено значение
/// @internal
int parse_int_u_hex(const char** str, format_specifier_t format_specifier,
                    void* dest) {
  int result = -1;
  unsigned long number = 0;
  int chars_to_read = format_specifier.width;

  skip_spaces(str);

  // пропускаем 0x / 0X, если они есть и дальше идет валидная 16-ричная цифра
  if ((chars_to_read == 0 || chars_to_read > 2) && isprefixedxnum(*str)) {
    *str += 2;
    chars_to_read -= 2;
  }

  while (isxdigit(**str) &&
         (format_specifier.width == 0 || chars_to_read > 0)) {
    number = number * 16 + s21_digittoint(**str);
    (*str)++;
    chars_to_read--;
    result = 0;
  }

  if (dest != S21_NULL && result == 0) {
    if (format_specifier.length == LEN_DEFAULT)
      *(unsigned*)dest = (unsigned)number;
    else if (format_specifier.length == LEN_SHORT)
      *(unsigned short*)dest = (unsigned short)number;
    else if (format_specifier.length == LEN_LONG)
      *(unsigned long*)dest = (unsigned long)number;
    result = 1;
  }

  return result;
}

/// @brief Функция парсинга %i
/// Парсит знаковые целые (десятичные, восьмеричные, шестнадцатеричные)
/// @param str - Входная строка
/// @param format_specifier - Структура форматного спецификатора
/// @param dest - Указатель на память, куда нужно записать значение (NULL, если
/// писать не надо)
/// @return -1 Если конвертация не удалась
/// @return 0 Если конвертация удалась, но присвоения не было (dest == NULL)
/// @return 1 Если конвертация удалась, и в dest присвоено значение
/// @internal
int parse_int(const char** str, format_specifier_t format_specifier,
              void* dest) {
  int result = -1;
  int chars_to_read = format_specifier.width;
  unsigned long number = 0;
  int sign = 1;

  skip_spaces(str);

  // пробуем прочитать знак
  if (**str == '+') {
    (*str)++;
    if (chars_to_read) chars_to_read--;
  } else if (**str == '-') {
    sign = -1;
    (*str)++;
    if (chars_to_read) chars_to_read--;
  }

  // определяем тип записи (шестнадцатеричная, восьмеричная, десятичная)
  if ((format_specifier.width == 0 || chars_to_read > 2) && **str == '0' &&
      (*(*str + 1) == 'x' || *(*str + 1) == 'X') && isxdigit(*(*str + 2))) {
    // HEX
    result = parse_int_u_hex(str,
                             (format_specifier_t){.is_suppressed = 0,
                                                  .length = LEN_LONG,
                                                  .width = chars_to_read,
                                                  .specifier = SPEC_INT_U_HEX},
                             &number);
  } else if ((format_specifier.width == 0 || chars_to_read > 0) &&
             **str == '0') {
    // OCT
    result = parse_int_u_oct(str,
                             (format_specifier_t){.is_suppressed = 0,
                                                  .length = LEN_LONG,
                                                  .width = chars_to_read,
                                                  .specifier = SPEC_INT_U_OCT},
                             &number);
  } else if ((format_specifier.width == 0 || chars_to_read > 0) &&
             isdigit(**str)) {
    // DEC
    result = parse_int_u_dec(str,
                             (format_specifier_t){.is_suppressed = 0,
                                                  .length = LEN_LONG,
                                                  .width = chars_to_read,
                                                  .specifier = SPEC_INT_U_DEC},
                             &number);
  }

  number *= sign;

  if (dest != S21_NULL && result == 1) {
    if (format_specifier.length == LEN_DEFAULT)
      *(int*)dest = (int)number;
    else if (format_specifier.length == LEN_SHORT)
      *(short*)dest = (short)number;
    else if (format_specifier.length == LEN_LONG)
      *(long*)dest = (long)number;
  } else if (result == 1) {
    result = 0;
  }

  return result;
}

/// @brief Функция парсинга %f
/// @param str - Входная строка
/// @param format_specifier - Структура форматного спецификатора
/// @param dest - Указатель на память, куда нужно записать значение (NULL, если
/// писать не надо)
/// @return -1 Если конвертация не удалась
/// @return 0 Если конвертация удалась, но присвоения не было (dest == NULL)
/// @return 1 Если конвертация удалась, и в dest присвоено значение
/// @internal
int parse_float(const char** str, format_specifier_t format_specifier,
                void* dest) {
  int result = -1;
  int chars_to_read = format_specifier.width;
  long double number = 0.0;
  long double int_part = 0.0;
  long double frac_part = 0.0;
  int sign = 1;
  int exp_val = 0;
  int exp_sign = 1;

  skip_spaces(str);

  // пробуем прочитать знак
  if (**str == '+') {
    (*str)++;
    if (chars_to_read) chars_to_read--;
  } else if (**str == '-') {
    sign = -1;
    (*str)++;
    if (chars_to_read) chars_to_read--;
  }

  // пробуем читать целую часть
  while (isdigit(**str) && (format_specifier.width == 0 || chars_to_read > 0)) {
    int_part = int_part * 10.0 + s21_digittoint(**str);
    (*str)++;
    chars_to_read--;
    result = 0;
  }

  // пробуем читать точку и дробную часть
  if (**str == '.' && (format_specifier.width == 0 || chars_to_read > 0)) {
    (*str)++;
    if (chars_to_read) chars_to_read--;
    long double divisor = 1.0;
    while (isdigit(**str) &&
           (format_specifier.width == 0 || chars_to_read > 0)) {
      divisor *= 10.0;
      long double frac_add = s21_digittoint(**str) / divisor;
      frac_part += frac_add;
      // frac_part = frac_part * 10.0 + s21_digittoint(**str);
      (*str)++;
      if (chars_to_read) chars_to_read--;
      result = 0;
    }
  }

  // пробуем читать экспоненту
  if (result == 0 && (**str == 'e' || **str == 'E') &&
      (format_specifier.width == 0 || chars_to_read > 0)) {
    (*str)++;
    // знак экспоненты
    if (**str == '+') {
      (*str)++;
      if (chars_to_read) chars_to_read--;
    } else if (**str == '-') {
      exp_sign = -1;
      (*str)++;
      if (chars_to_read) chars_to_read--;
    }
    // значение экспоненты
    while (isdigit(**str) &&
           (format_specifier.width == 0 || chars_to_read > 0)) {
      exp_val = exp_val * 10 + s21_digittoint(**str);
      (*str)++;
      if (chars_to_read) chars_to_read--;
    }
    exp_val *= exp_sign;
  }

  // собираем число
  number = sign * (int_part + frac_part);
  number *= pow(10.0, exp_val);

  if (dest != S21_NULL && result == 0) {
    if (format_specifier.length == LEN_DEFAULT)
      *(float*)dest = (float)number;
    else if (format_specifier.length == LEN_LONG)
      *(double*)dest = (double)number;
    else if (format_specifier.length == LEN_LONG_DOUBLE)
      *(long double*)dest = (long double)number;

    result = 1;
  }

  return result;
}

/// @brief Функция парсинга %p
/// @param str - Входная строка
/// @param format_specifier - Структура форматного спецификатора
/// @param dest - Указатель на память, куда нужно записать значение (NULL, если
/// писать не надо)
/// @return -1 Если конвертация не удалась
/// @return 0 Если конвертация удалась, но присвоения не было (dest == NULL)
/// @return 1 Если конвертация удалась, и в dest присвоено значение
/// @internal
int parse_pointer(const char** str, format_specifier_t format_specifier,
                  void** dest) {
  int result = -1;
  uintptr_t ptr_value = 0;
  int chars_to_read = format_specifier.width;

  skip_spaces(str);

  if ((chars_to_read == 0 || chars_to_read > 2) && isprefixedxnum(*str)) {
    *str += 2;
    chars_to_read -= 2;

    while (isxdigit(**str) &&
           (format_specifier.width == 0 || chars_to_read > 0)) {
      ptr_value = ptr_value * 16 + s21_digittoint(**str);
      (*str)++;
      chars_to_read--;
      result = 0;
    }

    if (dest != S21_NULL && result == 0) {
      *dest = (void*)ptr_value;
      result = 1;
    }
  }

  return result;
}

/// @brief Функция обработки %n
/// Присваивает в переменную по указателю количество прочитанных из входной
/// строки символов до текущего момента
/// @param str - Входная строка (текущая позиция)
/// @param str_start - Указатель на начало входной строки
/// @param dest - Указатель на память, куда нужно записать значение (NULL, если
/// писать не надо)
/// @return Всегда возвращает 0
int parse_count(const char** str, const char* str_start, int* dest) {
  if (dest != S21_NULL) {
    *dest = *str - str_start;
  }
  return 0;
}

/// @brief Функция парсинга спецификатора %%
/// @param str
/// @return 0 - сматчились с %. Смещает указатель строки на следующий за %
/// символ.
/// @return -1 - не сматчились с %. Не смещает указатель строки.
/// @internal
int parse_percent(const char** str) {
  int result;

  skip_spaces(str);

  if (**str == '%') {
    result = 0;
    (*str)++;
  } else
    result = -1;

  return result;
}