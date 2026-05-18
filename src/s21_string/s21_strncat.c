#include "s21_string.h"

char *s21_strncat(char *dest, const char *src, s21_size n) {
  char *dest_con = dest;
  while (*dest_con != '\0') {
    dest_con++;
  }
  while (n-- > 0 && *src != '\0') {
    *dest_con = *src;
    dest_con++;
    src++;
  }
  *dest_con = '\0';
  return dest;
}