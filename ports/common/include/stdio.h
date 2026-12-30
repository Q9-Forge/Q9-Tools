#ifndef Q9_COMMON_STDIO_H
#define Q9_COMMON_STDIO_H
#include <stddef.h>
#include <stdarg.h>
#include <stdint.h>
typedef struct q9_file FILE;
#define stdin ((FILE *)(uintptr_t)1)
#define stdout ((FILE *)(uintptr_t)2)
#define stderr ((FILE *)(uintptr_t)3)
#define EOF (-1)
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
int printf(const char *, ...) __attribute__((format(printf,1,2)));
int fprintf(FILE *, const char *, ...) __attribute__((format(printf,2,3)));
int vfprintf(FILE *, const char *, va_list);
int fputs(const char *, FILE *);
int putchar(int);
int fputc(int, FILE *);
char *fgets(char *, int, FILE *);
FILE *fopen(const char *, const char *);
int fclose(FILE *);
size_t fread(void *, size_t, size_t, FILE *);
int fgetc(FILE *);
int ungetc(int, FILE *);
int ferror(FILE *);
int feof(FILE *);
int fseek(FILE *, long, int);
long ftell(FILE *);
size_t fwrite(const void *,size_t,size_t,FILE *);
int fflush(FILE *);
void rewind(FILE *);
int puts(const char *);
int sprintf(char *,const char *,...) __attribute__((format(printf,2,3)));
int snprintf(char *,size_t,const char *,...) __attribute__((format(printf,3,4)));
int vsnprintf(char *,size_t,const char *,va_list);
int remove(const char *);
int rename(const char *,const char *);
#define putc(c,f) fputc((c),(f))
#define getc(f) fgetc(f)
#endif
