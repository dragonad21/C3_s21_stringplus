#include <stdlib.h>

#include "s21_string.h"

void *s21_insert(const char *src, const char *str, s21_size start_index) {
  if (src == S21_NULL || str == S21_NULL) {
    return S21_NULL;
  }

  s21_size src_len = s21_strlen(src);
  s21_size str_len = s21_strlen(str);
  s21_size result_len;

  int error_flag = 0;
  char *result = S21_NULL;

  if (start_index > src_len) {
    error_flag = 1;
  }

  if (error_flag == 0) {
    result_len = src_len + str_len;
    result = (char *)malloc(result_len + 1);

    if (result == S21_NULL) {
      error_flag = 1;
    }
  }

  if (error_flag == 0) {
    for (s21_size i = 0; i < start_index; i++) {
      result[i] = src[i];
    }
    for (s21_size i = 0; i < str_len; i++) {
      result[start_index + i] = str[i];
    }
    for (s21_size i = start_index; i < src_len; i++) {
      result[str_len + i] = src[i];
    }
    result[result_len] = '\0';
  }

  return (error_flag == 0) ? result : S21_NULL;
}