/* OS-9000 error display: 16-bit group and 16-bit number, decimal minimum width 3.
   Pass a stored error value to Q9_ERROR_ARGS; its argument is evaluated twice. */
#ifndef Q9_ERROR_H
#define Q9_ERROR_H
#define Q9_ERROR_FORMAT "%03u:%03u"
#define Q9_ERROR_ARGS(value) \
    (unsigned int)(((unsigned long)(value) >> 16) & 0xffffUL), \
    (unsigned int)((unsigned long)(value) & 0xffffUL)
/* Commands supply the operation and filename. The OS writes the error line. */
#ifdef Q9_COMMON_STDIO_H
int q9_report_error(unsigned int path, unsigned int error);
#define Q9_REPORT_ERROR(code) (void)q9_report_error(2, (unsigned int)(code))
#else
#define Q9_REPORT_ERROR(code) (void)fprintf(stderr, "Error #" Q9_ERROR_FORMAT "\015", Q9_ERROR_ARGS(code))
#endif
/* Statement macros only. QCC (68k) supports neither variadic macros nor a
   parenthesised cast as a statement, ((void)f()); */
#define Q9_REPORT(code, text) do { fputs(text, stderr); Q9_REPORT_ERROR(code); } while (0)
#define Q9_REPORTF(code, format, value) \
    do { fprintf(stderr, format, value); Q9_REPORT_ERROR(code); } while (0)
#endif
