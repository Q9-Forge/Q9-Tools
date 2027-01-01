//-------------------------------------------------------------------------------------------------
// File:        ps_native.c
//
// Description: UNIX ps for the 64-bit systems: list processes with the usual options.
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

#define MAX_SELECTED    16      // process IDs, users or terminals given on the command line

enum format { FORMAT_DEFAULT, FORMAT_FULL, FORMAT_LONG, FORMAT_USER };

static struct {
    int every;                  // -e, -A: all processes
    int with_tty;               // -a, BSD a
    int without_tty;            // BSD x
    int format;                 // enum format
    int no_header;              // --no-headers
    int pid_count;
    unsigned int pids[MAX_SELECTED];
    int user_count;
    u_int32 users[MAX_SELECTED];            // group << 16 | user
    int tty_count;
    const char *ttys[MAX_SELECTED];
} options;

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    ps [-aAefl] [-p pid,...] [-t tty,...] [-u user,...] [--no-headers]" U_NL
          "          ps [aux]" U_NL
          "Purpose:  report a snapshot of the current processes" U_NL
          "          default: processes of the caller on the same terminal" U_NL
          "     -A, -e     select all processes" U_NL
          "     -a         select all processes with a terminal" U_NL
          "     -f         full format (UID PID PPID C STIME TTY TIME CMD)" U_NL
          "     -l         long format (S UID PID PPID PRI SZ TTY TIME CMD)" U_NL
          "     -p list    select by process ID" U_NL
          "     -t list    select by terminal" U_NL
          "     -u list    select by user name or group.user" U_NL
          "     a          BSD: all processes with a terminal" U_NL
          "     u          BSD: user oriented format" U_NL
          "     x          BSD: also processes without a terminal" U_NL
          "SZ and MEM are the memory of the process in KiB." U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    split_list
// Description: Take over a comma separated list. The list is split in place.
// Parameter:   char *list                              list from the command line
//              int kind                                'p', 't' or 'u'
// Return:      int                                     1 on success, 0 if invalid or too long
//-------------------------------------------------------------------------------------------------
static int split_list(char *list, int kind)
{
    char *item;
    unsigned int group;
    unsigned int user;

    for (item = strtok(list, ", "); item != NULL; item = strtok(NULL, ", ")) {
        if (kind == 'p') {
            if (options.pid_count == MAX_SELECTED || atoi(item) <= 0) return 0;
            options.pids[options.pid_count++] = (unsigned int)atoi(item);
        } else if (kind == 'u') {
            if (options.user_count == MAX_SELECTED || !u_user_owner(item, &group, &user)) return 0;
            options.users[options.user_count++] = (u_int32)group << 16 | user;
        } else {
            if (options.tty_count == MAX_SELECTED) return 0;
            options.ttys[options.tty_count++] = *item == '/' ? item + 1 : item;
        }
    }
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    selected
// Description: Decide whether a process is listed.
// Parameter:   const struct n_process *p               process
//              const struct n_process *self            calling process, or NULL
// Return:      int                                     1 if selected
//-------------------------------------------------------------------------------------------------
static int selected(const struct n_process *p, const struct n_process *self)
{
    int index;
    int has_tty = p->tty[0] != '?';
    int own = self == NULL || p->info.p_owner == self->info.p_owner;

    if (options.every) return 1;
    for (index = 0; index < options.pid_count; ++index)
        if (options.pids[index] == p->info.p_id) return 1;
    for (index = 0; index < options.user_count; ++index)
        if (options.users[index] == p->info.p_owner) return 1;
    for (index = 0; index < options.tty_count; ++index)
        if (strcmp(p->tty + (p->tty[0] == '/'), options.ttys[index]) == 0) return 1;
    if (options.pid_count || options.user_count || options.tty_count) return 0;
    if (options.with_tty) return has_tty;
    if (options.without_tty) return own;
    return own && (self == NULL || strcmp(p->tty, self->tty) == 0);
}

//-------------------------------------------------------------------------------------------------
// Function:    format_start
// Description: Write the start time: hour and minute for today, otherwise month and day.
// Parameter:   time_t start                            start time, 0 if unknown
//              char *out                               receives up to 6 characters
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void format_start(time_t start, char *out)
{
    time_t now = time(NULL);
    struct tm *t;
    int day;
    int year;

    strcpy(out, "?");
    if (start == 0 || (t = localtime(&now)) == NULL) return;
    day = t->tm_yday;
    year = t->tm_year;
    if ((t = localtime(&start)) == NULL) return;
    if (t->tm_yday == day && t->tm_year == year) sprintf(out, "%02d:%02d", t->tm_hour, t->tm_min);
    else sprintf(out, "%s%02d", u_month_names[t->tm_mon], t->tm_mday);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_process
// Description: Print one line in the selected format.
// Parameter:   const struct n_process *p               process
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_process(const struct n_process *p)
{
    static const char states[] = "?RRIWSZT";    // by kernel state, free to suspended
    unsigned int seconds = (unsigned int)((p->info.p_uticks + p->info.p_sticks) / N_TICKS);
    unsigned int kib = (unsigned int)((p->info.p_datasz + U_KILO - 1) / U_KILO);
    unsigned int id = p->info.p_id;
    int state = p->info.p_state < sizeof states - 1 ? states[p->info.p_state] : '?';
    const char *tty = p->tty + (p->tty[0] == '/');
    char name[U_NAME_MAX];
    char start[16];
    char cpu[24];

    sprintf(cpu, "%02u:%02u:%02u", seconds / 3600, seconds / 60 % 60, seconds % 60);
    if (options.format == FORMAT_DEFAULT) {
        printf("%5u %-8s %8s %s" U_NL, id, tty, cpu, p->info.p_name);
        return;
    }
    if (options.format == FORMAT_LONG) {
        sprintf(name, "%u.%u", p->group, p->user);
        printf("%c %5s %5u %5u %3u %5u %-8s %8s %s" U_NL, state, name, id, (unsigned int)p->info.p_pid,
               (unsigned int)p->info.p_prior, kib, tty, cpu, p->info.p_name);
        return;
    }
    u_user_name(p->group, p->user, name);
    format_start(p->start, start);
    if (options.format == FORMAT_FULL)
        printf("%-8s %5u %5u 0 %5s %-8s %8s %s" U_NL, name, id, (unsigned int)p->info.p_pid, start,
               tty, cpu, p->info.p_name);
    else
        printf("%-8s %5u %3u %5u %-4c %-5s %8s %s" U_NL, name, id, (unsigned int)p->info.p_prior,
               kib, state, start, cpu, p->info.p_name);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and list the selected processes.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error, 2 on wrong usage
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    static const char headers[][56] = {"  PID TTY          TIME CMD",
        "UID        PID  PPID C STIME TTY          TIME CMD",
        "S   UID   PID  PPID PRI    SZ TTY          TIME CMD",
        "USER       PID PRI   MEM STAT START     TIME COMMAND"};
    const struct n_process *self;
    int count;
    int index;
    int arg;

    memset(&options, 0, sizeof options);
    for (arg = 1; arg < argc; ++arg) {
        char *text = argv[arg];
        int dash = *text == '-';
        if (strcmp(text, "--no-headers") == 0) { options.no_header = 1; continue; }
        if (dash) ++text;
        for (; *text; ++text) {
            if (dash && *text == '?') { usage(); return 0; }
            if (dash && (*text == 'A' || *text == 'e')) options.every = 1;
            else if (*text == 'a') options.with_tty = 1;
            else if (!dash && *text == 'x') options.without_tty = 1;
            else if (!dash && *text == 'u') options.format = FORMAT_USER;
            else if (dash && *text == 'f') options.format = FORMAT_FULL;
            else if (dash && *text == 'l') options.format = FORMAT_LONG;
            else if (dash && (*text == 'p' || *text == 't' || *text == 'u')) {
                int kind = *text;
                char *list = text[1] ? text + 1 : arg + 1 < argc ? argv[++arg] : NULL;
                if (list == NULL || !split_list(list, kind)) {
                    fprintf(stderr, "ps: invalid list for -%c" U_NL, kind);
                    return 2;
                }
                break;
            } else return u_bad_option("ps", *text);
        }
    }
    if (options.with_tty && options.without_tty) options.every = 1;
    count = n_read();
    if (count < 0) { fputs("ps: can't read the process table" U_NL, stderr); return 1; }
    self = n_self(count);
    if (!options.no_header) printf("%s" U_NL, headers[options.format]);
    for (index = 0; index < count; ++index)
        if (selected(n_list + index, self)) print_process(n_list + index);
    return 0;
}
