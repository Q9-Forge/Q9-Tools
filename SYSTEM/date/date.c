//-------------------------------------------------------------------------------------------------
// File:        date.c
//
// Description: Display the system date and time, the time only (-m) or the Julian day and
//              the seconds since midnight (-j).
// Owner:       afoe / cla
// Version:     0.12
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-04| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Reword usage and diagnostic messages                                     | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <time.h>

//-------------------------------------------------------------------------------------------------
// Function:    julian_day
// Description: Compute the Julian day number of a date of the Gregorian calendar.
// Parameter:   const struct tm *value                  local date
// Return:      unsigned long                           Julian day number
//-------------------------------------------------------------------------------------------------
static unsigned long julian_day(const struct tm *value)
{
    int year;
    int month;
    int day;
    int a;
    int y;
    int m;

    year = value->tm_year + 1900;
    month = value->tm_mon + 1;
    day = value->tm_mday;
    a = (14 - month) / 12;
    y = year + 4800 - a;
    m = month + 12 * a - 3;
    return (unsigned long)(day + (153 * m + 2) / 5 + 365 * y +
                           y / 4 - y / 100 + y / 400 - 32045);
}

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   date [<opts>]\015", stdout);
    fputs("Purpose: print current system date and time\015", stdout);
    fputs("     -m        show 24-hour time only (HH:MM:SS)\015", stdout);
    fputs("     -j        show Julian day number and seconds since midnight\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and print the current date and time.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    int military;
    int julian;
    time_t now;
    struct tm *local;

    military = 0;
    julian = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) {
            usage();
            return 0;
        } else if (strcmp(*argv, "-m") == 0) {
            military = 1;
        } else if (strcmp(*argv, "-j") == 0) {
            julian = 1;
        } else {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
            return 1;
        }
    }

    if (military && julian) {
        fputs("-m and -j cannot be combined\015", stderr);
        return 1;
    }

    now = time((time_t *)0);
    local = localtime(&now);
    if (local == NULL) {
        fputs("can't get system time\015", stderr);
        return 1;
    }
    if (julian) {
        printf("Julian date: %lu time: %lu\015", julian_day(local),
               (unsigned long)(local->tm_hour * 3600 + local->tm_min * 60 +
                               local->tm_sec));
        return 0;
    }
    if (military)
        printf("%02d:%02d:%02d\015", local->tm_hour, local->tm_min,
               local->tm_sec);
    else
        printf("%s %d, %d %02d:%02d:%02d\015", local->tm_mon == 0 ? "January" :
               local->tm_mon == 1 ? "February" : local->tm_mon == 2 ? "March" :
               local->tm_mon == 3 ? "April" : local->tm_mon == 4 ? "May" :
               local->tm_mon == 5 ? "June" : local->tm_mon == 6 ? "July" :
               local->tm_mon == 7 ? "August" : local->tm_mon == 8 ? "September" :
               local->tm_mon == 9 ? "October" : local->tm_mon == 10 ? "November" :
               "December", local->tm_mday, local->tm_year + 1900,
               local->tm_hour, local->tm_min, local->tm_sec);
    return 0;
}
