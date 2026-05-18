#include "s21_string.h"

char* s21_strpbrk(const char* str1, const char* str2) {
  char* result = S21_NULL;
  int find = 0;

  for (s21_size i = 0; str1[i] != '\0' && !find; ++i) {
    for (s21_size j = 0; str2[j] != '\0' && !find; ++j) {
      if (str1[i] == str2[j]) {
        result = (char*)str1 + i;
        find = 1;
      }
    }
  }

  return result;
}