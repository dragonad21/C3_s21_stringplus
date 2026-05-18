#include "s21_string.h"

char *s21_strchr(const char *str, int c) {
  const unsigned char *p = (const unsigned char *)str;
  unsigned char target = (unsigned char)c;
  char *result = S21_NULL;

  while (*p != '\0' && *p != target) {
    p++;
  }

  if (*p == target) {
    result = (char *)p;
  }

  return result;
}