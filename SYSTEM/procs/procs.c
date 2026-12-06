//-------------------------------------------------------------------------------------------------
// File:        procs.c
//
// Description: Display the process table: IDs, owner, priority, state and module of each process.
// Owner:       afoe / cla
// Version:     0.21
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
// 26-11-30| 0.13| ARM64 snapshot adapter and native-width display                          | cod
// 26-12-06| 0.20| 68k: columns as the reference (state letter, signal, CPU time, age,     | cla
//         |     | module name with Q$CpyMem, -a with call and byte counters)               |
// 26-12-06| 0.21| Module names end at NUL or at a high-bit character (review)              | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include "../../include/q9_error.h"
#include <stdlib.h>
#include <string.h>
#include <process.h>
#if !defined(__Q9_ARM64__) && !defined(__Q9_X86__)
#include <stdint.h>
#include <module.h>
#include <setsys.h>
#endif

#if defined(__Q9_ARM64__)
typedef struct q9_arm64_process q9_process_info;
#elif defined(__Q9_X86__)
typedef struct q9_x86_process q9_process_info;
#endif

struct options {
    int extended;
    int alternate;
    int every;
    int both;
    int pid_count;
    process_id pids[16];
};

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the command syntax and options.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   procs [<opts>] [<pids>]\015", stdout);
    fputs("Purpose: list active processes and their state\015", stdout);
    fputs("     -a    show alternate process information\015", stdout);
    fputs("     -e    include all active processes\015", stdout);
    fputs("     -b    show regular and alternate information\015", stdout);
#ifdef __Q9_ARM64__
    fputs("     -x    show extended tick/preemption accounting\015", stdout);
#endif
}

#ifdef __Q9_ARM64__
#include "procs_arm64.h"
#elif defined(__Q9_X86__)


//-------------------------------------------------------------------------------------------------
// Function:    print_process
// Description: Print one native process descriptor, with alternate data for -a/-b.
// Parameter:   q9_process_info *process          copy of the process descriptor
//              struct options *options                 command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_process(q9_process_info *process, struct options *options)
{
    printf("%5lu %5lu %04lx.%04lx %5u %8lu %08lx $%08lx\015",
        (unsigned long)process->p_id,(unsigned long)process->p_pid,
        (unsigned long)(process->p_owner>>16),(unsigned long)(process->p_owner&65535U),
        process->p_prior,(unsigned long)process->p_datasz,(unsigned long)process->p_state,
        (unsigned long)process->p_pmodul);
    if (options->alternate || options->both)
        printf("       Age %u  F$calls %lu  I$calls %lu  User ticks %lu  System ticks %lu\015",
            process->p_age,(unsigned long)process->p_fcalls,(unsigned long)process->p_icalls,
            (unsigned long)process->p_uticks,(unsigned long)process->p_sticks);
}

//-------------------------------------------------------------------------------------------------
// Function:    selected_pid
// Description: Check whether a process ID was selected on the command line.
// Parameter:   struct options *options                 command line options
//              process_id pid                          process ID
// Return:      int                                     1 if selected or no IDs given, else 0
//-------------------------------------------------------------------------------------------------
static int selected_pid(struct options *options, process_id pid)
{
    int index;

    if (options->pid_count == 0)
        return 1;
    for (index = 0; index < options->pid_count; ++index)
        if (options->pids[index] == pid)
            return 1;
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options, read the process table and print the selected processes.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct options options;
    q9_process_info process;
    unsigned int limit;
    unsigned char table_copy[4096];
    u_int32 table_size;
    error_code error;
    process_id pid;
    unsigned int index;
    unsigned int shown;

    options.alternate = 0;
    options.every = 0;
    options.both = 0;
    options.pid_count = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) {
            usage();
            return 0;
        } else if (strcmp(*argv, "-a") == 0) {
            options.alternate = 1;
        } else if (strcmp(*argv, "-e") == 0) {
            options.every = 1;
        } else if (strcmp(*argv, "-b") == 0) {
            options.both = 1;
        } else if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
            return 1;
        } else {
            if (options.pid_count >= 16) {
                fputs("too many process ids\015", stderr);
                return 1;
            }
            index = (unsigned int)atoi(*argv);
            if (index == 0 || index > 255) {
                fprintf(stderr, "invalid process id \"%s\"\015", *argv);
                return 1;
            }
            options.pids[options.pid_count++] = (process_id)index;
        }
    }

    /* ARM64 returns a count followed by live PIDs. Other targets use the DBT.
       F$GPrDBT copies the process descriptor base table into user memory.
       Its entries are kernel pointers, so they are intentionally not
       followed here.  F$GPrDsc is then used to copy each descriptor. */
    table_size = sizeof table_copy;
    error = _os_get_prtbl(table_copy, &table_size);
    if (error != 0) {
        fprintf(stderr, "can't get process DBT (error " Q9_ERROR_FORMAT ").\015",
                Q9_ERROR_ARGS(error));
        return 1;
    }
    fputs("  PID  PPID Group.User Prior MemBytes State Module\015",stdout);
    fputs("---- ---- ------- ----- ------ --- - ------------\015", stdout);
    shown = 0;
    if (table_size < 4) return 1;
    limit=*(u_int32 *)table_copy;
    if (limit > (table_size-4)/4) { fputs("process table exceeds buffer capacity\015",stderr); return 1; }
    for (index = 1; index <= limit; ++index) {
        pid = (process_id)index;
        table_size = sizeof process;
        error = _os_gprdsc(pid, &process, &table_size);
        if (error != 0 || table_size < 16 ||
            process.p_id == 0 ||
            !selected_pid(&options, pid))
            continue;
        print_process(&process, &options);
        ++shown;
    }
    if (shown == 0)
        fputs("no readable process descriptors.\015", stderr);
    return 0;
}

#else

#define DESC_BYTES      1024    // bytes copied of a process descriptor (all fields used lie below)
#define PID_LIMIT       256     // process IDs are tried from 1 up to below this limit
#define MAX_PIDS        16      // process IDs accepted on the command line
#define SYSTEM_PROCESS  1       // process ID of the system process (shown with -e only)
#define NAME_SIZE       32      // buffer for a module name (with NUL)
#define NAME_END_BIT    0x80    // high bit set: last character of a module name
#define NAME_CHAR_MASK  0x7f    // character bits of a module name byte
#define SYSTEM_MEMORY   0       // owner process ID 0 makes Q$CpyMem read system memory
#define GETSYS_READ     0x80000000U // _getsys(): read (not set) the system global
#define GETSYS_WORD     2       // _getsys(): size of a word value
#define GETSYS_LONG     4       // _getsys(): size of a long value
#define SYS_TICKS_SEC   0x0028  // system global: ticks per second (word)
#define SYS_JULIAN      0x0030  // system global: day number of today (long)
#define SYS_TO_MIDNIGHT 0x0034  // system global: seconds left until midnight (long)
#define SECONDS_PER_DAY 86400   // seconds of a day
#define SECONDS_PER_MIN 60      // seconds of a minute
#define MINUTES_PER_HR  60      // minutes of an hour
#define HUNDRED         100     // hundredths in the CPU time and in the memory size
#define KILOBYTE        1024    // bytes of a kilobyte

// Fields of a process descriptor, as byte offsets into the copy.
#define PD_ID           0x000   // process ID (word)
#define PD_PARENT       0x002   // parent process ID (word)
#define PD_GROUP        0x014   // group number of the owner (word)
#define PD_USER         0x016   // user number of the owner (word)
#define PD_PRIORITY     0x018   // priority (word)
#define PD_AGE          0x01A   // age for the scheduler (word)
#define PD_QUEUE        0x020   // queue letter: * current, a active, w waiting, s sleeping ...
#define PD_SIGNAL       0x026   // pending signal (word)
#define PD_MODULE       0x038   // address of the primary module (long)
#define PD_TICKS_FIRST  0x2B4   // CPU ticks, first of the two counters (user and system state)
#define PD_TICKS_SECOND 0x2B8   // CPU ticks, second counter; only the sum is shown
#define PD_START_DAY    0x2BC   // day number of the process start (long)
#define PD_START_SECOND 0x2C0   // second of the day of the process start (long)
#define PD_FCALLS       0x2C4   // number of system calls (long)
#define PD_ICALLS       0x2C8   // number of I/O calls (long)
#define PD_READ         0x2CC   // bytes read (long)
#define PD_WRITTEN      0x2D0   // bytes written (long)
#define PD_DATA_SIZE    0x330   // size of the data area (long)

// Q$CpyMem: copy memory owned by another process (here: the system); wrapper in procs_cpymem.a.
extern error_code _procs_cpymem(u_int16 owner_pid, u_int32 count, void *src, void *dst);

// System time, read once for the age of every process.
struct clock_now {
    int32_t day;                // day number of today
    int32_t second;             // second of the day
    int32_t ticks_per_second;   // tick rate of the system, 0 if unknown
};

//-------------------------------------------------------------------------------------------------
// Function:    get_word
// Description: Read a big-endian 16-bit value from the descriptor copy.
// Parameter:   const unsigned char *p                  first of the 2 bytes
// Return:      uint32_t                                value
//-------------------------------------------------------------------------------------------------
static uint32_t get_word(const unsigned char *p)
{
    return ((uint32_t)p[0] << 8) | p[1];
}

//-------------------------------------------------------------------------------------------------
// Function:    get_long
// Description: Read a big-endian 32-bit value from the descriptor copy.
// Parameter:   const unsigned char *p                  first of the 4 bytes
// Return:      uint32_t                                value
//-------------------------------------------------------------------------------------------------
static uint32_t get_long(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

//-------------------------------------------------------------------------------------------------
// Function:    terminate_name
// Description: Terminate a module name copied from memory. The name ends with a NUL byte or with
//              a character that has the high bit set (its low 7 bits are the last character),
//              whichever comes first; without either the name is cut after length bytes.
// Parameter:   char *name                              copied name bytes, NUL is written here
//              u_int32 length                          number of copied bytes
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void terminate_name(char *name, u_int32 length)
{
    u_int32 index;
    unsigned char byte;

    for (index = 0; index < length; ++index) {
        byte = (unsigned char)name[index];
        if (byte == 0) return;
        if (byte & NAME_END_BIT) {
            name[index] = (char)(byte & NAME_CHAR_MASK);
            name[index + 1] = 0;
            return;
        }
    }
    name[length] = 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    module_name
// Description: Copy the name of a module in system memory: the header gives the offset of the
//              name, which is read up to the end of the module at most and terminated
//              by terminate_name().
// Parameter:   uint32_t address                        address of the module header (0 = none)
//              char *name                              receives the name, "?" if unreadable
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void module_name(uint32_t address, char *name)
{
    mh_com header;
    u_int32 length;

    strcpy(name, "?");
    if (address == 0) return;
    if (_procs_cpymem(SYSTEM_MEMORY, sizeof header, (void *)address, &header) != 0) return;
    if (header._msync != MODSYNC || header._mname >= header._msize) return;
    length = header._msize - header._mname;
    if (length > NAME_SIZE - 1) length = NAME_SIZE - 1;
    if (_procs_cpymem(SYSTEM_MEMORY, length, (void *)(address + header._mname), name) != 0) {
        strcpy(name, "?");
        return;
    }
    terminate_name(name, length);
}

//-------------------------------------------------------------------------------------------------
// Function:    read_clock
// Description: Read today's day number, the second of the day and the tick rate from the
//              system globals.
// Parameter:   struct clock_now *now                   receives the values
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void read_clock(struct clock_now *now)
{
    now->day = _getsys(SYS_JULIAN, (int)(GETSYS_READ | GETSYS_LONG));
    now->second = SECONDS_PER_DAY - _getsys(SYS_TO_MIDNIGHT, (int)(GETSYS_READ | GETSYS_LONG));
    now->ticks_per_second = _getsys(SYS_TICKS_SEC, (int)(GETSYS_READ | GETSYS_WORD));
    if (now->ticks_per_second < 0) now->ticks_per_second = 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_regular
// Description: Print the regular line of a process: IDs, owner, priority, data area size,
//              signal, state, CPU time, age and module.
// Parameter:   const unsigned char *desc               copy of the process descriptor
//              const struct clock_now *now             system time and tick rate
//              const char *name                        name of the primary module
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_regular(const unsigned char *desc, const struct clock_now *now, const char *name)
{
    uint32_t data = get_long(desc + PD_DATA_SIZE);
    uint32_t ticks = get_long(desc + PD_TICKS_FIRST) + get_long(desc + PD_TICKS_SECOND);
    int32_t age;
    unsigned char queue = desc[PD_QUEUE];

    printf("%3u %3u %3u.%-3u %5u ", (unsigned int)get_word(desc + PD_ID),
           (unsigned int)get_word(desc + PD_PARENT), (unsigned int)get_word(desc + PD_GROUP),
           (unsigned int)get_word(desc + PD_USER), (unsigned int)get_word(desc + PD_PRIORITY));
    printf("%4u.%02uk %3u %c ", (unsigned int)(data / KILOBYTE),
           (unsigned int)(data % KILOBYTE * HUNDRED / KILOBYTE),
           (unsigned int)get_word(desc + PD_SIGNAL), queue ? queue : '-');
    if (now->ticks_per_second > 0)
        printf("%8u.%02u ", (unsigned int)(ticks / (uint32_t)now->ticks_per_second),
               (unsigned int)(ticks % (uint32_t)now->ticks_per_second * HUNDRED /
                              (uint32_t)now->ticks_per_second));
    else
        printf("%11s ", "-");
    age = (now->day - (int32_t)get_long(desc + PD_START_DAY)) * SECONDS_PER_DAY +
          now->second - (int32_t)get_long(desc + PD_START_SECOND);
    if (age < 0) age = 0;
    printf("%2u:%02u %s\015", (unsigned int)(age / (SECONDS_PER_MIN * MINUTES_PER_HR)),
           (unsigned int)(age / SECONDS_PER_MIN % MINUTES_PER_HR), name);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_alternate
// Description: Print the alternate line of a process (-a): IDs, age, system and I/O call
//              counts, bytes read and written, module.
// Parameter:   const unsigned char *desc               copy of the process descriptor
//              const char *name                        name of the primary module
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_alternate(const unsigned char *desc, const char *name)
{
    printf("%3u %3u %5u ", (unsigned int)get_word(desc + PD_ID),
           (unsigned int)get_word(desc + PD_PARENT), (unsigned int)get_word(desc + PD_AGE));
    printf("%9u %7u ", (unsigned int)get_long(desc + PD_FCALLS),
           (unsigned int)get_long(desc + PD_ICALLS));
    printf("%7u %7u %s\015", (unsigned int)get_long(desc + PD_READ),
           (unsigned int)get_long(desc + PD_WRITTEN), name);
}

//-------------------------------------------------------------------------------------------------
// Function:    list_processes
// Description: Copy the descriptor of every process and print the selected ones in the
//              regular or the alternate form.
// Parameter:   const struct options *options           command line options
//              int alternate                           1: alternate form (-a), 0: regular form
// Return:      unsigned int                            number of processes shown
//-------------------------------------------------------------------------------------------------
static unsigned int list_processes(const struct options *options, int alternate)
{
    static unsigned char desc[DESC_BYTES];
    struct clock_now now;
    char name[NAME_SIZE];
    u_int32 size;
    unsigned int pid;
    int index;
    int selected;
    unsigned int shown = 0;

    read_clock(&now);
    if (alternate)
        fputs(" Id PId Aging   F$calls I$calls    Read Written Module\015", stdout);
    else
        fputs(" Id PId Grp.Usr  Prior  DatSiz Sig S    CPU Time   Age Module\015", stdout);
    for (pid = 1; pid < PID_LIMIT; ++pid) {
        size = sizeof desc;
        if (_os_gprdsc((process_id)pid, desc, &size) != 0 || size <= PD_DATA_SIZE ||
            get_word(desc + PD_ID) != pid)
            continue;
        selected = options->pid_count == 0 && (pid != SYSTEM_PROCESS || options->every);
        for (index = 0; index < options->pid_count; ++index)
            if (options->pids[index] == (process_id)pid) selected = 1;
        if (!selected) continue;
        module_name(get_long(desc + PD_MODULE), name);
        if (alternate) print_alternate(desc, name);
        else print_regular(desc, &now, name);
        ++shown;
    }
    return shown;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and print the regular table, the alternate table (-a) or
//              both (-b).
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct options options;
    const char *text;
    int arg;
    int value;
    unsigned int shown;

    memset(&options, 0, sizeof options);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (*text == '-') {
            while (*++text) {
                if (*text == '?') { usage(); return 0; }
                if (*text == 'a') options.alternate = 1;
                else if (*text == 'e') options.every = 1;
                else if (*text == 'b') options.both = 1;
                else { fprintf(stderr, "procs: unrecognized option '%c'\015", *text); return 1; }
            }
        } else {
            value = atoi(text);
            if (value <= 0 || value >= PID_LIMIT) {
                fprintf(stderr, "procs: invalid process id '%s'\015", text);
                return 1;
            }
            if (options.pid_count == MAX_PIDS) { fputs("procs: too many process ids\015", stderr); return 1; }
            options.pids[options.pid_count++] = (process_id)value;
        }
    }
    shown = 0;
    if (!options.alternate || options.both) shown = list_processes(&options, 0);
    if (options.alternate || options.both) shown += list_processes(&options, 1);
    if (shown == 0) {
        fputs("procs: no readable process descriptors\015", stderr);
        return 1;
    }
    return 0;
}

#endif /* __Q9_ARM64__ */
