#ifndef Q9_COMMON_STDLIB_H
#define Q9_COMMON_STDLIB_H
#include <stddef.h>
unsigned long strtoul(const char *, char **, int);
long strtol(const char *, char **, int);
int atoi(const char *);
long atol(const char *);
void *malloc(size_t);
char *getenv(const char *);
void free(void *);
void *calloc(size_t,size_t);
void *realloc(void *,size_t);
void qsort(void *,size_t,size_t,int (*)(const void *,const void *));
void exit(int) __attribute__((noreturn));
#endif
