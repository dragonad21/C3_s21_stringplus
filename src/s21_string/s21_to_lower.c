#include <stdlib.h>

#include "s21_string.h"

void *s21_to_lower(const char *str) {
  if (str == S21_NULL) return S21_NULL;
  int error_flag = 0;

  s21_size len = s21_strlen(str);

  char *result = (char *)malloc(len + 1);
  if (result == S21_NULL) {
    error_flag = 1;
  } else {
    s21_strncpy(result, str, len + 1);

    for (s21_size i = 0; i < len; i++) {
      if (result[i] >= 'A' && result[i] <= 'Z') {
        result[i] += 32;
      }
    }
    result[len] = '\0';
  }

  return (error_flag == 0) ? result : S21_NULL;
}