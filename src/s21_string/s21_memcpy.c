#include "s21_string.h"

void *s21_memcpy(void *dest, const void *src, s21_size n) {
  unsigned char *pdest = (unsigned char *)dest;
  const unsigned char *psrc = (const unsigned char *)src;

  for (s21_size i = 0; i < n; i++) {
    pdest[i] = psrc[i];
  }

  return dest;
}