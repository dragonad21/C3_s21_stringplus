#include "s21_string.h"

int s21_strncmp(const char* str1, const char* str2, s21_size n) {
  int result = 0;

  int finish = 0;

  for (s21_size i = 0; i < n && !result && !finish; ++i) {
    result = (unsigned char)str1[i] - (unsigned char)str2[i];
    if (str1[i] == '\0' || str2[i] == '\0') {
      finish = 1;
    }
  }

  return result;
}
