#include <stdlib.h>

#include "s21_string.h"

void *s21_trim(const char *src, const char *trim_chars) {
  if (src == S21_NULL) return S21_NULL;

  int error_flag = 0;
  char *result = S21_NULL;
  s21_size src_len = s21_strlen(src);

  if (src_len == 0) {
    result = malloc(1);
    if (result == S21_NULL) {
      error_flag = 1;
    } else {
      result[0] = '\0';
    }
  } else {
    if (trim_chars == S21_NULL || *trim_chars == '\0')
      trim_chars = " \t\n\r\f\v";

    const char *start = src;
    const char *end = src + src_len - 1;

    while (*start != '\0' && s21_strchr(trim_chars, *start) != S21_NULL) {
      start++;
    }
    while (end >= start && s21_strchr(trim_chars, *end) != S21_NULL) {
      end--;
    }

    s21_size result_len = (end >= start) ? (end - start + 1) : 0;

    result = (char *)malloc(result_len + 1);
    if (result == S21_NULL) {
      error_flag = 1;
    } else {
      if (result_len > 0) {
        s21_strncpy(result, start, result_len);
      }
      result[result_len] = '\0';
    }
  }

  return (error_flag == 0) ? result : S21_NULL;
}