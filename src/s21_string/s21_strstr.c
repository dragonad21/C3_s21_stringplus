#include "s21_string.h"

char *s21_strstr(const char *haystack, const char *needle) {
  if (haystack == S21_NULL || needle == S21_NULL) return S21_NULL;
  if (*needle == '\0') return (char *)haystack;

  s21_size haystack_len = s21_strlen(haystack);
  s21_size needle_len = s21_strlen(needle);

  char *result = S21_NULL;
  if (needle_len <= haystack_len) {
    int found_flag = 0;

    for (int i = 0; haystack[i] != '\0' && found_flag == 0; i++) {
      int j = 0;
      int temp_i = i;

      while (haystack[temp_i] == needle[j] && haystack[temp_i] != '\0' &&
             needle[j] != '\0') {
        temp_i++;
        j++;
      }

      if (needle[j] == '\0') {
        result = (char *)(haystack + i);
        found_flag = 1;
      }
    }
  }

  return result;
}