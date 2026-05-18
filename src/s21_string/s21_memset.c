
#include "s21_string.h"

void *s21_memset(void *str, int c, s21_size n) {
  unsigned char *psrc = (unsigned char *)str;
  unsigned char value = (unsigned char)c;

  for (s21_size i = 0; i < n; i++) {
    psrc[i] = value;
  }

  return str;
}