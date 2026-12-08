#ifndef Q9_ARM64_STDIO_H
#define Q9_ARM64_STDIO_H
#include <stddef.h>
#include <stdarg.h>
#include <stdint.h>
#ifdef _Q9
typedef int FILE;
#else
typedef struct q9_file FILE;
#endif
#define stdin ((FILE *)(uintptr_t)1)
#define stdout ((FILE *)(uintptr_t)2)
#define stderr ((FILE *)(uintptr_t)3)
#define EOF (-1)
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#ifdef _Q9
#define Q9_ARM64_PRINTF_FORMAT(a,b)
#else
#define Q9_ARM64_PRINTF_FORMAT(a,b) __attribute__((format(printf,a,b)))
#endif
int printf(const char *, ...) Q9_ARM64_PRINTF_FORMAT(1,2);
int fprintf(FILE *, const char *, ...) Q9_ARM64_PRINTF_FORMAT(2,3);
int vfprintf(FILE *, const char *, va_list);
int fputs(const char *, FILE *);
int putchar(int);
int fputc(int, FILE *);
char *fgets(char *, int, FILE *);
FILE *fopen(const char *, const char *);
int fclose(FILE *);
size_t fread(void *, size_t, size_t, FILE *);
int fgetc(FILE *);
int ferror(FILE *);
int feof(FILE *);
int fseek(FILE *, long, int);
long ftell(FILE *);
size_t fwrite(const void *,size_t,size_t,FILE *);
int fflush(FILE *);
void rewind(FILE *);
int puts(const char *);
int sprintf(char *,const char *,...) Q9_ARM64_PRINTF_FORMAT(2,3);
int snprintf(char *,size_t,const char *,...) Q9_ARM64_PRINTF_FORMAT(3,4);
#undef Q9_ARM64_PRINTF_FORMAT
int remove(const char *);
int rename(const char *,const char *);
#define putc(c,f) fputc((c),(f))
#define getc(f) fgetc(f)
#endif
