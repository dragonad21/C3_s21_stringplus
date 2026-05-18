#include "s21_string.h"

void* s21_memmove(void* dest, const void* src, s21_size n) {
  char* d = (char*)dest;
  const char* s = (const char*)src;

  if (d < s) {
    for (s21_size i = 0; i < n; i++) {
      d[i] = s[i];
    }
  } else if (d > s) {
    for (s21_size i = n; i > 0; i--) {
      d[i - 1] = s[i - 1];
    }
  }
  return dest;
}
