#ifndef Q9_COMMON_STDLIB_H
#define Q9_COMMON_STDLIB_H
unsigned long strtoul(const char *, char **, int);
long strtol(const char *, char **, int);
int atoi(const char *);
#include <stddef.h>
void *malloc(size_t);
void free(void *);
long atol(const char *);
#endif
