#include "s21_string.h"

s21_size s21_strlen(const char* str) {
  s21_size size = 0;

  while (str[size] != '\0') {
    size++;
  }

  return size;
}