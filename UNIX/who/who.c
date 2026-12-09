//-------------------------------------------------------------------------------------------------
// File:        who.c
//
// Description: Show who is logged on (UNIX who). Q9 keeps no login records: a login session
//              is a command shell on a terminal whose parent is not a shell on the same
//              terminal; its start time is the login time.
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

#define UNIX_PROCESSES
#include "../common/unix.h"

// Command line options.
struct options {
    int heading;                // -H
    int count;                  // -q: names and number of users only
    int mine;                   // -m, "am i": only the terminal of the caller
    int pids;                   // -u: add the process ID of the shell
    int boot;                   // -b: time of the last system start
};

static struct options options;
static unsigned int who_pids[U_MAX_PIDS];   // IDs from the process table

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    who [-bHmqsu] [am i]" U_NL, stdout);
    fputs("Purpose:  print information about users who are currently logged in" U_NL, stdout);
    fputs("     -b     time of last system boot" U_NL, stdout);
    fputs("     -H     print a line of column headings" U_NL, stdout);
    fputs("     -m     only the terminal of the caller (same as 'am i')" U_NL, stdout);
    fputs("     -q     all login names and number of users logged on" U_NL, stdout);
    fputs("     -s     print only name, line and time (default)" U_NL, stdout);
    fputs("     -u     add the process ID of the login shell" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_time
// Description: Print a start time as "YYYY-MM-DD HH:MM".
// Parameter:   int32_t day                             day number, 0 if unknown
//              int32_t second                          second of the day
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_time(int32_t day, int32_t second)
{
    int year;
    int month;
    int mday;

    if (day == 0) {
        fputs("?               ", stdout);
        return;
    }
    u_day_to_date(day, &year, &month, &mday);
    printf("%04d-%02d-%02d %02d:%02d", year, month, mday, (int)(second / 3600),
           (int)(second / 60 % 60));
}

//-------------------------------------------------------------------------------------------------
// Function:    boot_time
// Description: Print the time of the last system start: the start of the oldest process.
// Parameter:   void                                    no parameter
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int boot_time(void)
{
    struct u_process process;
    int count = u_process_ids(who_pids);
    int index;

    for (index = 0; index < count; ++index) {
        if (u_read_process(who_pids[index], &process, 0) && process.start_day != 0) {
            fputs("         system boot  ", stdout);
            print_time(process.start_day, process.start_second);
            fputs(U_NL, stdout);
            return 0;
        }
    }
    fputs("who: can't determine the boot time" U_NL, stderr);
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and list the login sessions.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error, 2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct u_process *sessions;
    struct u_process *session;
    struct u_process self;
    const char *text;
    char name[U_NAME_MAX];
    int count;
    int index;
    int shown = 0;
    int arg;

    memset(&options, 0, sizeof options);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (strcmp(text, "am") == 0 && arg + 1 < argc &&
            (strcmp(argv[arg + 1], "i") == 0 || strcmp(argv[arg + 1], "I") == 0)) {
            options.mine = 1;
            ++arg;
            continue;
        }
        if (text[0] != '-') {
            fprintf(stderr, "who: extra operand '%s'" U_NL, text);
            return 2;
        }
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'b': options.boot = 1; break;
            case 'H': options.heading = 1; break;
            case 'm': options.mine = 1; break;
            case 'q': options.count = 1; break;
            case 's': break;
            case 'u': options.pids = 1; break;
            default: return u_bad_option("who", *text);
            }
        }
    }
    if (options.boot) return boot_time();
    sessions = (struct u_process *)malloc(U_MAX_PIDS * sizeof(struct u_process));
    if (sessions == NULL) {
        fputs("who: out of memory" U_NL, stderr);
        return 1;
    }
    count = u_sessions(sessions);
    if (count < 0) {
        fputs("who: can't read the process table" U_NL, stderr);
        return 1;
    }
    if (options.mine && !u_read_process(_unix_pid(), &self, 0)) self.tty[0] = 0;
    if (options.count) {
        for (index = 0; index < count; ++index) {
            session = sessions + index;
            u_user_name(session->group, session->user, name);
            printf("%s%s", index > 0 ? " " : "", name);
        }
        printf(U_NL "# users=%d" U_NL, count);
        return 0;
    }
    if (options.heading)
        printf("NAME     LINE         TIME            %s" U_NL, options.pids ? "  PID" : "");
    for (index = 0; index < count; ++index) {
        session = sessions + index;
        if (options.mine && strcmp(session->tty, self.tty) != 0) continue;
        u_user_name(session->group, session->user, name);
        printf("%-8s %-12s ", name, session->tty);
        print_time(session->start_day, session->start_second);
        if (options.pids) printf(" %5u", session->pid);
        fputs(U_NL, stdout);
        ++shown;
    }
    return 0;
}
