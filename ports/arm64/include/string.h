#ifndef Q9_ARM64_STRING_H
#define Q9_ARM64_STRING_H
#include <stddef.h>
char *strcpy(char *, const char *);
char *strchr(const char *, int);
size_t strlen(const char *);
int strcmp(const char *, const char *);
int strncmp(const char *, const char *, size_t);
int memcmp(const void *, const void *, size_t);
void *memcpy(void *, const void *, size_t);
void *memset(void *, int, size_t);
#endif
