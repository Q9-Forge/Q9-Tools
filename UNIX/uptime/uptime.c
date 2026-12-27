//-------------------------------------------------------------------------------------------------
// File:        uptime.c
//
// Description: Tell how long the system has been running (UNIX uptime): current time, time
//              since the system start, number of logged-in users and, as Q9 keeps no load
//              average, the number of processes. The system start is the start of the oldest
//              process.
// Owner:       afoe / ada
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-08| 0.10| Initial version                                                          | ada
//---------+-----+--------------------------------------------------------------------------+------

#ifdef Q9_NATIVE_PROGRAM
#include <programs/user.h>
#include "native_cpu.h"
#include "q9help.h"

/* The native console ABI exposes a build string and a 100 Hz tick count. */
int q9a_program(const char *args, const struct q9a_fork_params *startup)
{
    if (startup && q9_help_requested(args, startup->param_size)) {
        put("Usage: uptime\rPurpose: Show seconds since boot.\r");
        return 0;
    }
    number((uint64_t)call(Q9A_TICKS, 0, 0).value / 100);
    put(" seconds\r\n");
    return 0;
}
#else
#define UNIX_PROCESSES
#include "../common/unix.h"

static unsigned int uptime_pids[U_MAX_PIDS];    // IDs from the process table

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    uptime [-ps]" U_NL, stdout);
    fputs("Purpose:  tell how long the system has been running" U_NL, stdout);
    fputs("     -p   show uptime in pretty format" U_NL, stdout);
    fputs("     -s   system up since, in yyyy-mm-dd HH:MM:SS format" U_NL, stdout);
    fputs("Q9 keeps no load average: the number of processes is shown instead." U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    plural
// Description: Print "n word" or "n words" with a separator before it.
// Parameter:   int32_t value                           number
//              const char *word                        singular word
//              int *first                              1 before the first item, cleared here
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void plural(int32_t value, const char *word, int *first)
{
    printf("%s%d %s%s", *first ? "" : ", ", (int)value, word, value == 1 ? "" : "s");
    *first = 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and print the uptime line.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error, 2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct u_clock now;
    struct u_process process;
    struct u_process *sessions;
    const char *text;
    int32_t boot_day = 0;
    int32_t boot_second = 0;
    int32_t up;
    int32_t days;
    int32_t hours;
    int32_t minutes;
    int pretty = 0;
    int since = 0;
    int count;
    int processes = 0;
    int users;
    int index;
    int first = 1;
    int year;
    int month;
    int mday;
    int arg;

    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] != '-') {
            fprintf(stderr, "uptime: extra operand '%s'" U_NL, text);
            return 2;
        }
        while (*++text) {
            if (*text == '?') { usage(); return 0; }
            if (*text == 'p') pretty = 1;
            else if (*text == 's') since = 1;
            else return u_bad_option("uptime", *text);
        }
    }
    u_read_clock(&now);
    count = u_process_ids(uptime_pids);
    if (count < 0) {
        fputs("uptime: can't read the process table" U_NL, stderr);
        return 1;
    }
    for (index = 0; index < count; ++index) {
        if (!u_read_process(uptime_pids[index], &process, 0)) continue;
        ++processes;
        if (process.start_day == 0) continue;
        if (boot_day == 0 || process.start_day < boot_day ||
            (process.start_day == boot_day && process.start_second < boot_second)) {
            boot_day = process.start_day;
            boot_second = process.start_second;
        }
    }
    if (boot_day == 0) {
        fputs("uptime: can't determine the system start" U_NL, stderr);
        return 1;
    }
    if (since) {
        u_day_to_date(boot_day, &year, &month, &mday);
        printf("%04d-%02d-%02d %02d:%02d:%02d" U_NL, year, month, mday, (int)(boot_second / 3600),
               (int)(boot_second / 60 % 60), (int)(boot_second % 60));
        return 0;
    }
    up = (now.day - boot_day) * U_SECONDS_DAY + now.second - boot_second;
    if (up < 0) up = 0;
    days = up / U_SECONDS_DAY;
    hours = up / 3600 % 24;
    minutes = up / 60 % 60;
    if (pretty) {
        fputs("up ", stdout);
        if (days > 0) plural(days, "day", &first);
        if (hours > 0) plural(hours, "hour", &first);
        if (minutes > 0 || first) plural(minutes, "minute", &first);
        fputs(U_NL, stdout);
        return 0;
    }
    sessions = (struct u_process *)malloc(U_MAX_PIDS * sizeof(struct u_process));
    users = sessions != NULL ? u_sessions(sessions) : 0;
    if (users < 0) users = 0;
    printf(" %02d:%02d:%02d up ", (int)(now.second / 3600), (int)(now.second / 60 % 60),
           (int)(now.second % 60));
    if (days > 0) printf("%d day%s, ", (int)days, days == 1 ? "" : "s");
    if (hours > 0) printf("%2d:%02d", (int)hours, (int)minutes);
    else printf("%d min", (int)minutes);
    printf(",  %d user%s,  %d processes" U_NL, users, users == 1 ? "" : "s", processes);
    return 0;
}
#endif
