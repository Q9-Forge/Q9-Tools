/* OS-9000 error display: 16-bit group and 16-bit number, decimal minimum width 3.
   Pass a stored error value to Q9_ERROR_ARGS; its argument is evaluated twice. */
#ifndef Q9_ERROR_H
#define Q9_ERROR_H
#define Q9_ERROR_FORMAT "%03u:%03u"
#define Q9_ERROR_ARGS(value) \
    (unsigned int)(((unsigned long)(value) >> 16) & 0xffffUL), \
    (unsigned int)((unsigned long)(value) & 0xffffUL)
#endif
