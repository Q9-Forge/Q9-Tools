//-------------------------------------------------------------------------------------------------
// File:        sleep.c
//
// Description: Suspend the process for a number of ticks or seconds, or until a signal
//              arrives (count 0).
// Owner:       afoe / cla
// Version:     0.13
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
// 26-12-02| 0.13| _os9_sleep as declared in signal.h                                       | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   sleep [<opts>] [<count>] [<opts>]\015", stdout);
    fputs("Purpose: pause execution for a duration or until a signal arrives\015", stdout);
    fputs("     -s        interpret <count> as seconds instead of clock ticks\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and sleep for the requested duration.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error or signal
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    int seconds_mode;
    u_int32 count;
    u_int32 ticks;
    char *end;
    int count_seen;

    seconds_mode = 0;
    count = 0;
    count_seen = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) {
            usage();
            return 0;
        } else if (strcmp(*argv, "-s") == 0) {
            seconds_mode = 1;
        } else if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
            return 1;
        } else {
            if (count_seen) {
                fprintf(stderr, "unexpected argument \"%s\"\015", *argv);
                return 1;
            }
            count = (u_int32)strtoul(*argv, &end, 0);
            if (*end != 0) {
                fprintf(stderr, "invalid count \"%s\"\015", *argv);
                return 1;
            }
            count_seen = 1;
        }
    }
    /* count * 256 must fit into the 31 bits below the high bit ($7FFFFF seconds). */
    if (seconds_mode && count>8388607U) {
        fputs("seconds value is too large\015",stderr);
        return 1;
    }
    /* Both Q9 targets accept high-bit 1/256-second units.
     * A fixed 60-Hz assumption gives the wrong duration on other clocks. */
    ticks = seconds_mode ? (0x80000000U | count * 256U) : count;
    if (_os9_sleep(&ticks) != 0) {
        fputs("sleep interrupted\015", stderr);
        return 1;
    }
    return 0;
}
