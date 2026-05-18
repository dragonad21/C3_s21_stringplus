#include "s21_string.h"

char *s21_strtok(char *str, const char *delim) {
  static char *str_saved = S21_NULL;
  char *result = S21_NULL;

  if (delim == S21_NULL) {
    return S21_NULL;
  }

  if (str == S21_NULL) {
    str = str_saved;
  } else {
    str_saved = str;
  }

  if (str == S21_NULL || *str == '\0') {
    str_saved = S21_NULL;
    return S21_NULL;
  }

  while (*str != '\0' && s21_strchr(delim, *str) != S21_NULL) {
    str++;
  }

  if (*str == '\0') {
    str_saved = S21_NULL;
    return S21_NULL;
  }

  result = str;

  char *token_end = s21_strpbrk(str, delim);
  if (token_end != S21_NULL) {
    *token_end = '\0';
    str_saved = token_end + 1;
  } else {
    str_saved = S21_NULL;
  }

  return result;
}