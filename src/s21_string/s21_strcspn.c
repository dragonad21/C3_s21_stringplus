#include "s21_string.h"

// str1 - Строка в которой производим подсчет
// str2 - Строка символов, которые сверяем со строкой str1

s21_size s21_strcspn(const char* str1, const char* str2) {
  int find = 0;
  s21_size size = 0;

  for (s21_size i = 0; str1[i] != '\0' && !find; ++i) {
    for (s21_size j = 0; str2[j] != '\0' && !find; ++j) {
      if (str1[i] == str2[j]) {
        find = 1;
      }
    }
    if (!find) {
      size++;
    }
  }

  return size;
}