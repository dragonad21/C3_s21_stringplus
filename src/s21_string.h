#ifndef S21_STRING_H
#define S21_STRING_H

#define S21_NULL ((void*)0)

#ifdef __linux__
#define S21_LINUX_OS
#elif defined(__APPLE__)
#define S21_MAC_OS
#else
#error "Unsupported OS"
#endif

typedef unsigned long s21_size;

// string.h functions
void* s21_memchr(const void* str, int c, s21_size n);
int s21_memcmp(const void* str1, const void* str2, s21_size n);
void* s21_memcpy(void* dest, const void* src, s21_size n);
void* s21_memmove(void* dest, const void* src, s21_size n);
void* s21_memset(void* str, int c, s21_size n);
char* s21_strncat(char* dest, const char* src, s21_size n);
char* s21_strchr(const char* str, int c);
int s21_strncmp(const char* str1, const char* str2, s21_size n);
char* s21_strncpy(char* dest, const char* src, s21_size n);
s21_size s21_strcspn(const char* str1, const char* str2);
char* s21_strerror(int errnum);
s21_size s21_strlen(const char* str);
char* s21_strpbrk(const char* str1, const char* str2);
char* s21_strrchr(const char* str, int c);
char* s21_strstr(const char* haystack, const char* needle);
char* s21_strtok(char* str, const char* delim);

// sprintf and sscanf
int s21_sprintf(char* str, const char* format, ...);
int s21_sscanf(const char* str, const char* format, ...);

// Special string processing functions
void* s21_to_upper(const char* str);
void* s21_to_lower(const char* str);
void* s21_insert(const char* src, const char* str, s21_size start_index);
void* s21_trim(const char* src, const char* trim_chars);

#endif  // S21_STRING_H
