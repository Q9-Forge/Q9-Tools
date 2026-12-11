#ifndef Q9_COMMON_TIME_H
#define Q9_COMMON_TIME_H
#include <stdint.h>
typedef int64_t time_t;
struct tm { int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst; };
time_t time(time_t *);
struct tm *gmtime(const time_t *);
struct tm *localtime(const time_t *);
time_t mktime(struct tm *);
int _os_setime(time_t);
#endif
