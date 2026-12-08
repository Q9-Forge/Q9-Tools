//-------------------------------------------------------------------------------------------------
// File:        ps.c
//
// Description: Report a snapshot of the current processes (UNIX ps): selection of all
//              processes, processes of a user, a terminal or a list of IDs, and the default,
//              full (-f), long (-l) and BSD user (u) formats.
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

#define MAX_SELECTED    16      // process IDs, users or terminals given on the command line

// Output formats.
#define FORMAT_DEFAULT  0       // PID TTY TIME CMD
#define FORMAT_FULL     1       // -f: UID PID PPID C STIME TTY TIME CMD
#define FORMAT_LONG     2       // -l: S UID PID PPID PRI SZ TTY TIME CMD
#define FORMAT_USER     3       // BSD u: USER PID PRI MEM STAT START TIME COMMAND

// Command line options.
struct options {
    int every;                  // -e, -A, BSD ax: all processes
    int with_tty;               // -a, BSD a: all processes with a terminal
    int without_tty;            // BSD x: also processes without a terminal
    int format;                 // FORMAT_*
    int no_header;              // --no-headers
    int pid_count;
    unsigned int pids[MAX_SELECTED];        // -p
    int user_count;
    unsigned int users[MAX_SELECTED];       // -u: group << 16 | user
    int tty_count;
    const char *ttys[MAX_SELECTED];         // -t
};

static struct options options;
static struct u_clock now;
static unsigned int ps_pids[U_MAX_PIDS];    // IDs from the process table
static char list_copy[256];                 // split_list: copy of a list

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    ps [-aAefl] [-p pid,...] [-t tty,...] [-u user,...] [--no-headers]" U_NL,
          stdout);
    fputs("          ps [aux]" U_NL, stdout);
    fputs("Purpose:  report a snapshot of the current processes" U_NL, stdout);
    fputs("          default: processes of the caller on the same terminal" U_NL, stdout);
    fputs("     -A, -e     select all processes" U_NL, stdout);
    fputs("     -a         select all processes with a terminal" U_NL, stdout);
    fputs("     -f         full format (UID PID PPID C STIME TTY TIME CMD)" U_NL, stdout);
    fputs("     -l         long format (S UID PID PPID PRI SZ TTY TIME CMD)" U_NL, stdout);
    fputs("     -p list    select by process ID" U_NL, stdout);
    fputs("     -t list    select by terminal" U_NL, stdout);
    fputs("     -u list    select by user name or group.user" U_NL, stdout);
    fputs("     a          BSD: all processes with a terminal" U_NL, stdout);
    fputs("     u          BSD: user oriented format" U_NL, stdout);
    fputs("     x          BSD: also processes without a terminal" U_NL, stdout);
    fputs("SZ and MEM are the memory of the process in KiB; C is always 0." U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    split_list
// Description: Call add for every item of a list "a,b c".
// Parameter:   const char *list                        list
//              int kind                                'p', 'u' or 't'
// Return:      int                                     1 on success, 0 on an invalid item
//-------------------------------------------------------------------------------------------------
static int split_list(const char *list, int kind)
{
    char *copy = list_copy;
    char *item;
    unsigned int group;
    unsigned int user;

    strncpy(copy, list, sizeof list_copy - 1);
    copy[sizeof list_copy - 1] = 0;
    for (item = strtok(copy, ", "); item != NULL; item = strtok(NULL, ", ")) {
        if (kind == 'p') {
            if (options.pid_count == MAX_SELECTED || atoi(item) <= 0) return 0;
            options.pids[options.pid_count++] = (unsigned int)atoi(item);
        } else if (kind == 'u') {
            if (options.user_count == MAX_SELECTED || !u_user_owner(item, &group, &user)) {
                fprintf(stderr, "ps: user name does not exist: %s" U_NL, item);
                return 0;
            }
            options.users[options.user_count++] = (group << 16) | user;
        } else {
            if (options.tty_count == MAX_SELECTED) return 0;
            options.ttys[options.tty_count++] = list + (item - copy);
        }
    }
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    same_tty
// Description: Compare a device name with a -t item (with or without leading '/').
// Parameter:   const char *device                      device name of a process
//              const char *item                        -t item, ends at ',' ' ' or NUL
// Return:      int                                     1 if equal
//-------------------------------------------------------------------------------------------------
static int same_tty(const char *device, const char *item)
{
    if (*item == '/') ++item;
    while (*device && *item && *item != ',' && *item != ' ') {
        if (*device++ != *item++) return 0;
    }
    return *device == 0 && (*item == 0 || *item == ',' || *item == ' ');
}

//-------------------------------------------------------------------------------------------------
// Function:    selected
// Description: Check whether a process is shown.
// Parameter:   const struct u_process *process         process
//              uint32_t owner                          group and user of the caller
//              const char *my_tty                      terminal of the caller
// Return:      int                                     1 if shown
//-------------------------------------------------------------------------------------------------
static int selected(const struct u_process *process, uint32_t owner, const char *my_tty)
{
    int index;
    int listed = options.pid_count > 0 || options.user_count > 0 || options.tty_count > 0;
    uint32_t who = ((uint32_t)process->group << 16) | process->user;
    int has_tty = process->tty[0] != '?';

    if (options.every) return 1;
    for (index = 0; index < options.pid_count; ++index)
        if (options.pids[index] == process->pid) return 1;
    for (index = 0; index < options.user_count; ++index)
        if (options.users[index] == who) return 1;
    for (index = 0; index < options.tty_count; ++index)
        if (same_tty(process->tty, options.ttys[index])) return 1;
    if (listed) return 0;
    if (options.with_tty && options.without_tty) return 1;
    if (options.with_tty) return has_tty;
    if (options.without_tty) return who == owner;
    return who == owner && strcmp(process->tty, my_tty) == 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    format_cpu
// Description: CPU time as [dd-]hh:mm:ss (default) or m:ss (BSD format).
// Parameter:   uint32_t ticks                          CPU ticks
//              int bsd                                 1 for the BSD form
//              char *out                               receives the text
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void format_cpu(uint32_t ticks, int bsd, char *out)
{
    uint32_t seconds = now.ticks_per_second > 0 ? ticks / (uint32_t)now.ticks_per_second : 0;

    if (bsd) sprintf(out, "%u:%02u", (unsigned int)(seconds / 60), (unsigned int)(seconds % 60));
    else sprintf(out, "%02u:%02u:%02u", (unsigned int)(seconds / 3600),
                 (unsigned int)(seconds / 60 % 60), (unsigned int)(seconds % 60));
}

//-------------------------------------------------------------------------------------------------
// Function:    format_start
// Description: Start time as HH:MM for today, otherwise MonDD.
// Parameter:   const struct u_process *process         process
//              char *out                               receives the text
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void format_start(const struct u_process *process, char *out)
{
    int year;
    int month;
    int mday;

    if (process->start_day == 0) {
        strcpy(out, "?");
    } else if (process->start_day == now.day) {
        sprintf(out, "%02d:%02d", (int)(process->start_second / 3600),
                (int)(process->start_second / 60 % 60));
    } else {
        u_day_to_date(process->start_day, &year, &month, &mday);
        sprintf(out, "%s%02d", u_month_names[(month + 11) % 12], mday);
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    print_header
// Description: Print the column titles of the selected format.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_header(void)
{
    if (options.no_header) return;
    if (options.format == FORMAT_FULL)
        fputs("UID        PID  PPID  C STIME TTY          TIME CMD" U_NL, stdout);
    else if (options.format == FORMAT_LONG)
        fputs("S   UID   PID  PPID PRI    SZ TTY          TIME CMD" U_NL, stdout);
    else if (options.format == FORMAT_USER)
        fputs("USER       PID PRI  MEM STAT START   TIME COMMAND" U_NL, stdout);
    else
        fputs("  PID TTY          TIME CMD" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_process
// Description: Print one process in the selected format.
// Parameter:   const struct u_process *process         process
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_process(const struct u_process *process)
{
    char name[U_NAME_MAX];
    char cpu[16];
    char start[16];
    char owner[16];
    unsigned int kib = (unsigned int)((process->memory + U_KILO - 1) / U_KILO);

    format_cpu(process->ticks, options.format == FORMAT_USER, cpu);
    if (options.format == FORMAT_FULL || options.format == FORMAT_USER)
        u_user_name(process->group, process->user, name);
    if (options.format == FORMAT_FULL) {
        format_start(process, start);
        printf("%-8s %5u %5u  0 %5s %-8s %8s %s" U_NL, name, process->pid, process->ppid, start,
               process->tty, cpu, process->module);
    } else if (options.format == FORMAT_LONG) {
        sprintf(owner, "%u.%u", process->group, process->user);
        printf("%c %5s %5u %5u %3u %5u %-8s %8s %s" U_NL, process->state, owner, process->pid,
               process->ppid, process->priority, kib, process->tty, cpu, process->module);
    } else if (options.format == FORMAT_USER) {
        format_start(process, start);
        printf("%-8s %5u %3u %4u %-4c %-5s %6s %s" U_NL, name, process->pid, process->priority,
               kib, process->state, start, cpu, process->module);
    } else {
        printf("%5u %-8s %8s %s" U_NL, process->pid, process->tty, cpu, process->module);
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options, read the process table and print the selected processes.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error, 2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    unsigned int *pids = ps_pids;
    struct u_process process;
    struct u_process self;
    const char *text;
    const char *value;
    uint32_t owner;
    char my_tty[U_NAME_MAX];
    int count;
    int index;
    int arg;

    memset(&options, 0, sizeof options);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (strcmp(text, "--no-headers") == 0) { options.no_header = 1; continue; }
        if (text[0] != '-') {
            // BSD options without a dash
            for (; *text; ++text) {
                if (*text == 'a') options.with_tty = 1;
                else if (*text == 'x') options.without_tty = 1;
                else if (*text == 'u') options.format = FORMAT_USER;
                else return u_bad_option("ps", *text);
            }
            continue;
        }
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'A':
            case 'e': options.every = 1; break;
            case 'a': options.with_tty = 1; break;
            case 'f': options.format = FORMAT_FULL; break;
            case 'l': options.format = FORMAT_LONG; break;
            case 'p':
            case 't':
            case 'u':
                value = text[1] != 0 ? text + 1 : (arg + 1 < argc ? argv[++arg] : NULL);
                if (value == NULL || !split_list(value, *text)) {
                    fprintf(stderr, "ps: invalid or missing list for -%c" U_NL, *text);
                    return 2;
                }
                text = " ";
                break;
            default: return u_bad_option("ps", *text);
            }
            if (*text == ' ') break;
        }
    }
    if (options.with_tty && options.without_tty) options.every = 1;
    u_read_clock(&now);
    owner = _unix_owner();
    strcpy(my_tty, "?");
    if (u_read_process(_unix_pid(), &self, 0)) strcpy(my_tty, self.tty);
    count = u_process_ids(pids);
    if (count < 0) {
        fputs("ps: can't read the process table" U_NL, stderr);
        return 1;
    }
    print_header();
    for (index = 0; index < count; ++index) {
        if (!u_read_process(pids[index], &process, options.format == FORMAT_LONG ||
                            options.format == FORMAT_USER))
            continue;
        if (selected(&process, owner, my_tty)) print_process(&process);
    }
    return 0;
}
