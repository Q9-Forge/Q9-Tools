//-------------------------------------------------------------------------------------------------
// File:        who_native.c
//
// Description: UNIX who for the 64-bit systems: one line per terminal with a shell.
// Owner:       afoe / cla
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-30| 0.10| Initial version                                                          | cla
//---------+-----+--------------------------------------------------------------------------+------

#include "../common/processes_native.h"

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    who [-Hmqsu] [am i]" U_NL
          "Purpose:  print information about users who are currently logged in" U_NL
          "     -H     print a line of column headings" U_NL
          "     -m     only the terminal of the caller (same as 'am i')" U_NL
          "     -q     all login names and number of users logged on" U_NL
          "     -s     print only name, line and time (default)" U_NL
          "     -u     add the process ID of the login shell" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    session
// Description: Decide whether a process is the first shell of its terminal.
// Parameter:   int index                               process in n_list
//              int count                               processes in n_list
// Return:      int                                     1 if it stands for the session
//-------------------------------------------------------------------------------------------------
static int session(int index, int count)
{
    const struct n_process *p = n_list + index;
    int other;

    if (p->tty[0] == '?' || strcmp(p->info.p_name, "q9sh") != 0) return 0;
    for (other = 0; other < count; ++other)     // the shell that has run longest counts
        if (other != index && strcmp(n_list[other].info.p_name, "q9sh") == 0 &&
            strcmp(n_list[other].tty, p->tty) == 0 &&
            (n_list[other].info.p_age_ticks > p->info.p_age_ticks ||
             (n_list[other].info.p_age_ticks == p->info.p_age_ticks && other < index))) return 0;
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and print the sessions.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error, 2 on wrong usage
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    int heading = 0;
    int names = 0;
    int mine = 0;
    int pids = 0;
    const struct n_process *self;
    char name[U_NAME_MAX];
    int shown = 0;
    int count;
    int index;
    int arg;

    for (arg = 1; arg < argc; ++arg) {
        const char *text = argv[arg];
        if (strcmp(text, "am") == 0 && arg + 1 < argc && strcmp(argv[arg + 1], "i") == 0) {
            mine = 1;
            ++arg;
            continue;
        }
        if (*text != '-') { fprintf(stderr, "who: extra operand '%s'" U_NL, text); return 2; }
        while (*++text) {
            if (*text == '?') { usage(); return 0; }
            if (*text == 'H') heading = 1;
            else if (*text == 'm') mine = 1;
            else if (*text == 'q') names = 1;
            else if (*text == 'u') pids = 1;
            else if (*text != 's') return u_bad_option("who", *text);
        }
    }
    count = n_read();
    if (count < 0) { fputs("who: can't read the process table" U_NL, stderr); return 1; }
    self = n_self(count);
    if (heading && !names) printf("NAME     LINE         TIME            %s" U_NL, pids ? "   PID" : "");
    for (index = 0; index < count; ++index) {
        const struct n_process *p = n_list + index;
        struct tm *t;
        if (!session(index, count)) continue;
        if (mine && (self == NULL || strcmp(p->tty, self->tty) != 0)) continue;
        u_user_name(p->group, p->user, name);
        if (names) { printf("%s%s", shown++ ? " " : "", name); continue; }
        printf("%-8s %-12s ", name, p->tty + (p->tty[0] == '/'));
        t = p->start ? localtime(&p->start) : NULL;
        if (t == NULL) fputs("?               ", stdout);
        else printf("%04d-%02d-%02d %02d:%02d", t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
                    t->tm_hour, t->tm_min);
        if (pids) printf(" %5u", (unsigned int)p->info.p_id);
        fputs(U_NL, stdout);
        ++shown;
    }
    if (names) printf(U_NL "# users=%d" U_NL, shown);
    return 0;
}
