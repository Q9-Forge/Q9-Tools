//-------------------------------------------------------------------------------------------------
// File:        procs.c
//
// Description: Display the process table: IDs, owner, priority, state and module of each process.
// Owner:       afoe / cla
// Version:     0.31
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
// 26-12-06| 0.20| 68k: columns as the reference (state letter, signal, CPU time, age,      | cla
//         |     | module name with Q$CpyMem, -a with call and byte counters)               |
// 26-12-06| 0.21| Module names end at NUL or at a high-bit character (review)              | cla
// 26-12-06| 0.30| 68k: MemSiz from the memory block list, standard paths (Module & I/O),   | cla
//         |     | column Last, -b as two lines per process, only own processes without     |
//         |     | -e, listing from process 2 on, CPU time with minutes and hours, age      |
//         |     | rounded to the minute, messages as the reference                         |
// 26-12-06| 0.31| Bounds: reject a block table smaller than one entry, saturate MemSiz    | cla
//         |     | instead of wrapping around (review)                                      |
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include "../../include/q9_error.h"
#include <stdlib.h>
#include <string.h>
#include <process.h>
#if !defined(__Q9_ARM64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
#include <stdint.h>
#include <module.h>
#include <setsys.h>
#endif

#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__)
typedef struct q9_arm64_process q9_process_info;
#elif defined(__Q9_X86__)
typedef struct q9_os9000_process q9_process_info;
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
#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__)
    fputs("     -x    show extended tick/preemption accounting\015", stdout);
#endif
}

#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__)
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
#define DBT_BYTES       4096    // buffer for the copy of the process descriptor block table
#define DBT_ENTRY_BYTES 4       // bytes of a block table entry (address of a descriptor)
#define LONG_BYTES      4       // bytes of a long value in a copied memory area
#define FIRST_LISTED    2       // first process ID of the listing (1 is the system process)
#define PID_MAX         65535   // highest process ID accepted on the command line
#define MAX_PIDS        16      // process IDs accepted on the command line
#define NAME_SIZE       32      // buffer for a module name (with NUL)
#define DEVICE_SIZE     64      // buffer for a device name (with NUL)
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
#define HOURS_PER_DAY   24      // hours of a day
#define HUNDRED         100     // hundredths in the CPU time and in the memory size
#define KILOBYTE        1024    // bytes of a kilobyte
#define LAST_UNSET_DAY  2444239 // start day numbers up to this one (before 1980) count as unset
#define Q9_ERR_BPRCID   224     // QErr$BPrcID: no process with this ID (it ended meanwhile)
#define DEVNAME_FAILED  (-1)    // device_name(): the device name could not be read

// Fields of a process descriptor, as byte offsets into the copy.
#define PD_ID           0x000   // process ID (word)
#define PD_PARENT       0x002   // parent process ID (word)
#define PD_GROUP        0x014   // group number of the owner (word); with PD_USER one long
#define PD_USER         0x016   // user number of the owner (word)
#define PD_PRIORITY     0x018   // priority (word)
#define PD_AGE          0x01A   // age for the scheduler (word)
#define PD_QUEUE        0x020   // queue letter: * current, a active, w waiting, s sleeping ...
#define PD_LAST_CALL    0x021   // code of the last system call made in user state (byte)
#define PD_SIGNAL       0x026   // pending signal (word)
#define PD_MODULE       0x038   // address of the primary module (long)
#define PD_PATHS        0x168   // path table: system path numbers of the paths 0, 1, 2 ... (words)
#define PD_BLOCK_SIZES  0x228   // sizes of the allocated memory blocks (MEM_BLOCKS longs)
#define PD_TICKS_FIRST  0x2B4   // CPU ticks, first of the two counters (user and system state)
#define PD_TICKS_SECOND 0x2B8   // CPU ticks, second counter; only the sum is shown
#define PD_START_DAY    0x2BC   // day number of the process start (long)
#define PD_START_SECOND 0x2C0   // second of the day of the process start (long)
#define PD_FCALLS       0x2C4   // number of system calls (long)
#define PD_ICALLS       0x2C8   // number of I/O calls (long)
#define PD_READ         0x2CC   // bytes read (long)
#define PD_WRITTEN      0x2D0   // bytes written (long)
#define PD_MEM_LIST     0x2D8   // address of the memory block list of the process (long, 0 = none)
#define PD_DATA_SIZE    0x330   // size of the data area (long); the last field that is read

#define MEM_BLOCKS      32      // entries of the block size table in the descriptor
#define STD_PATHS       3       // standard paths shown: input, output and error output
#define PATH_ENTRY      2       // bytes of a path table entry

// Memory block list: blocks of MEM_LIST_BYTES, linked by the address at MEM_LIST_NEXT; each
// holds entries of (address, size) from MEM_LIST_FIRST on, an address of 0 marks a free entry.
#define MEM_LIST_BYTES  256     // bytes of one block of the list
#define MEM_LIST_NEXT   4       // address of the next block (long, 0 = last block)
#define MEM_LIST_FIRST  8       // offset of the first entry
#define MEM_ENTRY_BYTES 8       // bytes of an entry
#define MEM_ENTRY_SIZE  4       // offset of the size in an entry
#define MEM_LIST_LIMIT  64      // blocks followed at most (protection against a broken chain)
#define MEMORY_SATURATED 0xFFFFFFFFU // MemSiz shown when the sum exceeds 32 bits (broken list)

// Names of the system calls for the column Last, indexed by the call code.
#define SYSTEM_CALLS    0x61    // codes 0x00 ... 0x60 are system calls
#define IO_CALL_FIRST   0x80    // code of the first I/O call
#define IO_CALLS        0x13    // codes 0x80 ... 0x92 are I/O calls
#define UNKNOWN_CALL    "???"   // shown for a code without a name
#define UNKNOWN_AGE     "   ???" // shown in the column Age for an unset start day

static const char *const system_call_names[SYSTEM_CALLS] = {
    "Link",   "Load",   "Unlink", "Fork",   "Wait",   "Chain",  "Exit",    "Mem",      // 0x00
    "Send",   "Icpt",   "Sleep",  "SSpd",   "ID",     "SPrior", "STrap",   "PErr",     // 0x08
    "PrsNam", "CmpNam", "SchBit", "AllBit", "DelBit", "Time",   "STime",   "CRC",      // 0x10
    "GPrDsc", "GBlkMap","GModDir","CpyMem", "SUser",  "UnLoad", "RTE",     "GPrDBT",   // 0x18
    "Julian", "TLink",  "DFork",  "DExec",  "DExit",  "DatMod", "SetCRC",  "SetSys",   // 0x20
    "SRqMem", "SRtMem", "IRQ",    "IOQu",   "AProc",  "NProc",  "VModul",  "FindPD",   // 0x28
    "AllPD",  "RetPD",  "SSvc",   "IODel",  0,        0,        0,         "GProcP",   // 0x30
    "Move",   "AllRAM", "Permit", "Protect",0,        0,        0,         "AllTsk",   // 0x38
    "DelTsk", 0,        0,        0,        0,        0,        0,         0,          // 0x40
    0,        0,        0,        "AllPrc", "DelPrc", "ELink",  "FModul",  "MapBlk",   // 0x48
    "ClrBlk", "DelRAM", "SysDbg", "Event",  "Gregor", "SysID",  "Alarm",   "SigMask",  // 0x50
    "ChkMem", "UAcct",  "CCtl",   "GSPUMp", "SRqCMem","POSK",   "Panic",   "MBuf",     // 0x58
    "Trans"                                                                            // 0x60
};

static const char *const io_call_names[IO_CALLS] = {
    "Attach", "Detach", "Dup",    "Create", "Open",   "MakDir", "ChgDir",  "Delete",   // 0x80
    "Seek",   "Read",   "Write",  "ReadLn", "WritLn", "GetStt", "SetStt",  "Close",    // 0x88
    0,        0,        "SGetSt"                                                       // 0x90
};

// Marks of the standard paths in the column Module & I/O: input, output, error output.
static const char *const path_marks[STD_PATHS] = { "<", ">", ">>" };

// Q$CpyMem: copy memory owned by another process (or the system); wrapper in procs_cpymem.a.
extern error_code _procs_cpymem(u_int16 owner_pid, u_int32 count, void *src, void *dst);
// IQ$SGetSt with QSS_DevNam: name of the device of a system path; wrapper in procs_cpymem.a.
extern error_code _procs_devname(u_int16 system_path, char *name);
// Q$ID: group (high word) and user number (low word) of the caller; wrapper in procs_cpymem.a.
extern u_int32 _procs_owner(void);

// System time, read once for the age of every process.
struct clock_now {
    int32_t day;                // day number of today
    int32_t second;             // second of the day
    int32_t ticks_per_second;   // tick rate of the system, 0 if unknown
};

// What to show, derived from the options once.
struct view {
    int regular;                // regular columns (default, -b)
    int alternate;              // alternate columns (-a, -b)
    int every;                  // processes of all owners (-e)
    uint32_t owner;             // group and user of the caller
    struct clock_now now;       // system time
};

//-------------------------------------------------------------------------------------------------
// Function:    get_word
// Description: Read a big-endian 16-bit value from a copied memory area.
// Parameter:   const unsigned char *p                  first of the 2 bytes
// Return:      uint32_t                                value
//-------------------------------------------------------------------------------------------------
static uint32_t get_word(const unsigned char *p)
{
    return ((uint32_t)p[0] << 8) | p[1];
}

//-------------------------------------------------------------------------------------------------
// Function:    get_long
// Description: Read a big-endian 32-bit value from a copied memory area.
// Parameter:   const unsigned char *p                  first of the 4 bytes
// Return:      uint32_t                                value
//-------------------------------------------------------------------------------------------------
static uint32_t get_long(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

//-------------------------------------------------------------------------------------------------
// Function:    terminate_name
// Description: Terminate a name copied from memory. The name ends with a NUL byte or with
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
//              char *name                              receives the name, "<none>" without a
//                                                      module, "?" if unreadable
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void module_name(uint32_t address, char *name)
{
    mh_com header;
    u_int32 length;

    if (address == 0) {
        strcpy(name, "<none>");
        return;
    }
    strcpy(name, "?");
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
// Function:    add_memory
// Description: Add a block size to a memory sum; saturate at MEMORY_SATURATED instead of
//              wrapping around when inconsistent entries would exceed 32 bits.
// Parameter:   uint32_t total                          sum so far
//              uint32_t size                           block size to add
// Return:      uint32_t                                new sum (MEMORY_SATURATED on overflow)
//-------------------------------------------------------------------------------------------------
static uint32_t add_memory(uint32_t total, uint32_t size)
{
    if (size > MEMORY_SATURATED - total) return MEMORY_SATURATED;
    return total + size;
}

//-------------------------------------------------------------------------------------------------
// Function:    memory_size
// Description: Sum the memory of a process: the sizes of all entries in its memory block list,
//              or, if the process has no list, the block size table of the descriptor.
// Parameter:   const unsigned char *desc               copy of the process descriptor
// Return:      uint32_t                                memory of the process in bytes
//-------------------------------------------------------------------------------------------------
static uint32_t memory_size(const unsigned char *desc)
{
    static unsigned char list[MEM_LIST_BYTES];
    uint32_t address = get_long(desc + PD_MEM_LIST);
    uint32_t total = 0;
    unsigned int offset;
    int block;

    if (address == 0) {
        for (block = 0; block < MEM_BLOCKS; ++block)
            total = add_memory(total, get_long(desc + PD_BLOCK_SIZES + block * LONG_BYTES));
        return total;
    }
    for (block = 0; address != 0 && block < MEM_LIST_LIMIT; ++block) {
        if (_procs_cpymem((u_int16)get_word(desc + PD_ID), MEM_LIST_BYTES, (void *)address,
                          list) != 0)
            break;
        for (offset = MEM_LIST_FIRST; offset < MEM_LIST_BYTES; offset += MEM_ENTRY_BYTES)
            if (get_long(list + offset) != 0)
                total = add_memory(total, get_long(list + offset + MEM_ENTRY_SIZE));
        address = get_long(list + MEM_LIST_NEXT);
    }
    return total;
}

//-------------------------------------------------------------------------------------------------
// Function:    device_name
// Description: Read the name of the device of a system path with IQ$SGetSt.
// Parameter:   uint32_t path                           system path number
//              char *name                              receives the name (DEVICE_SIZE bytes)
// Return:      int                                     0 on success, DEVNAME_FAILED on error
//-------------------------------------------------------------------------------------------------
static int device_name(uint32_t path, char *name)
{
    memset(name, 0, DEVICE_SIZE);
    if (_procs_devname((u_int16)path, name) != 0) return DEVNAME_FAILED;
    terminate_name(name, DEVICE_SIZE - 1);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_module_io
// Description: Print the module name and the standard paths: each open path once, with the
//              device name after the marks of all standard paths that share it, as
//              "<>>>term" (all three on one path) or "<dd >>>term" (input on its own path).
// Parameter:   const unsigned char *desc               copy of the process descriptor
//              const char *name                        name of the primary module
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_module_io(const unsigned char *desc, const char *name)
{
    uint32_t paths[STD_PATHS];
    char device[DEVICE_SIZE];
    int first;
    int other;

    printf(" %s", name);
    for (first = 0; first < STD_PATHS; ++first)
        paths[first] = get_word(desc + PD_PATHS + first * PATH_ENTRY);
    for (first = 0; first < STD_PATHS; ++first) {
        if (paths[first] == 0 || device_name(paths[first], device) != 0) continue;
        putchar(' ');
        for (other = first; other < STD_PATHS; ++other) {
            if (other != first && paths[other] != paths[first]) continue;
            fputs(path_marks[other], stdout);
            if (other != first) paths[other] = 0;
        }
        fputs(device, stdout);
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    print_cpu_time
// Description: Print the CPU time as seconds, minutes:seconds or hours:minutes:seconds, each
//              with hundredths, in a column of 12 characters.
// Parameter:   uint32_t ticks                          CPU ticks of the process
//              int32_t rate                            ticks per second, 0 if unknown
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_cpu_time(uint32_t ticks, int32_t rate)
{
    uint32_t seconds = 0;
    uint32_t hundredths = 0;
    uint32_t hours;
    uint32_t minutes;

    if (rate > 0) {
        seconds = ticks / (uint32_t)rate;
        hundredths = ticks % (uint32_t)rate * HUNDRED / (uint32_t)rate;
    }
    hours = seconds / (SECONDS_PER_MIN * MINUTES_PER_HR);
    seconds %= SECONDS_PER_MIN * MINUTES_PER_HR;
    minutes = seconds / SECONDS_PER_MIN;
    seconds %= SECONDS_PER_MIN;
    if (hours != 0)
        printf(" %2u:%02u:%02u", (unsigned int)hours, (unsigned int)minutes,
               (unsigned int)seconds);
    else if (minutes != 0)
        printf("    %2u:%02u", (unsigned int)minutes, (unsigned int)seconds);
    else
        printf("       %2u", (unsigned int)seconds);
    printf(".%02u", (unsigned int)hundredths);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_age
// Description: Print the time since the start of the process as hours:minutes, rounded to the
//              minute; "???" if the start day is unset.
// Parameter:   const unsigned char *desc               copy of the process descriptor
//              const struct clock_now *now             system time
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_age(const unsigned char *desc, const struct clock_now *now)
{
    uint32_t start_day = get_long(desc + PD_START_DAY);
    int32_t seconds;
    int32_t days;
    int32_t minutes;
    int32_t hours;
    int negative = 0;

    if (start_day <= LAST_UNSET_DAY) {
        fputs(UNKNOWN_AGE, stdout);
        return;
    }
    seconds = now->second - (int32_t)get_long(desc + PD_START_SECOND);
    if (seconds < 0) {
        ++start_day;
        seconds += SECONDS_PER_DAY;
    }
    days = now->day - (int32_t)start_day;
    if (days < 0) {
        days = -1 - days;
        seconds = SECONDS_PER_DAY - seconds;
        negative = 1;
    }
    minutes = (seconds + SECONDS_PER_MIN / 2) / SECONDS_PER_MIN;
    hours = days * HOURS_PER_DAY + minutes / MINUTES_PER_HR;
    printf(" %2d:%02d", (int)(negative ? -hours : hours), (int)(minutes % MINUTES_PER_HR));
}

//-------------------------------------------------------------------------------------------------
// Function:    call_name
// Description: Name of the last system call of a process for the column Last.
// Parameter:   unsigned int code                       call code
// Return:      const char *                            name, UNKNOWN_CALL for an unnamed code
//-------------------------------------------------------------------------------------------------
static const char *call_name(unsigned int code)
{
    const char *name = 0;

    if (code >= IO_CALL_FIRST && code - IO_CALL_FIRST < IO_CALLS)
        name = io_call_names[code - IO_CALL_FIRST];
    else if (code < SYSTEM_CALLS)
        name = system_call_names[code];
    return name ? name : UNKNOWN_CALL;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_regular
// Description: Print the regular columns of a process: owner, priority, memory size, signal,
//              state, CPU time and age.
// Parameter:   const unsigned char *desc               copy of the process descriptor
//              const struct clock_now *now             system time and tick rate
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_regular(const unsigned char *desc, const struct clock_now *now)
{
    uint32_t memory = memory_size(desc);
    unsigned char queue = desc[PD_QUEUE];

    printf(" %3u.%-3u", (unsigned int)get_word(desc + PD_GROUP),
           (unsigned int)get_word(desc + PD_USER));
    printf(" %5u", (unsigned int)get_word(desc + PD_PRIORITY));
    printf(" %4u.%02uk", (unsigned int)(memory / KILOBYTE),
           (unsigned int)(memory % KILOBYTE * HUNDRED / KILOBYTE));
    printf(" %3u %c", (unsigned int)get_word(desc + PD_SIGNAL), queue ? queue : '-');
    print_cpu_time(get_long(desc + PD_TICKS_FIRST) + get_long(desc + PD_TICKS_SECOND),
                   now->ticks_per_second);
    print_age(desc, now);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_alternate
// Description: Print the alternate columns of a process: age, system and I/O call counts, last
//              call, bytes read and written.
// Parameter:   const unsigned char *desc               copy of the process descriptor
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_alternate(const unsigned char *desc)
{
    uint32_t fcalls = get_long(desc + PD_FCALLS);
    uint32_t icalls = get_long(desc + PD_ICALLS);

    printf(" %5u  ", (unsigned int)get_word(desc + PD_AGE));
    printf(" %7u %7u", (unsigned int)fcalls, (unsigned int)icalls);
    if (fcalls != 0 || icalls != 0)
        printf(" %-6s", call_name(desc[PD_LAST_CALL]));
    else
        fputs(" <none>", stdout);
    printf(" %7u %7u", (unsigned int)get_long(desc + PD_READ),
           (unsigned int)get_long(desc + PD_WRITTEN));
}

//-------------------------------------------------------------------------------------------------
// Function:    show_process
// Description: Copy the descriptor of a process and print it when it belongs to the caller or
//              -e is given: regular line, alternate line or both (the alternate columns then
//              follow on an indented second line).
// Parameter:   unsigned int pid                        process ID
//              const struct view *view                 what to show
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void show_process(unsigned int pid, const struct view *view)
{
    static unsigned char desc[DESC_BYTES];
    char name[NAME_SIZE];
    u_int32 size = sizeof desc;
    error_code error;

    error = _os_gprdsc((process_id)pid, desc, &size);
    if (error != 0) {
        if (error != Q9_ERR_BPRCID)
            fprintf(stderr, "procs: can't get process descriptor of %u - Error #"
                    Q9_ERROR_FORMAT "\015", pid, Q9_ERROR_ARGS(error));
        return;
    }
    if (size <= PD_DATA_SIZE || get_word(desc + PD_ID) != pid) return;
    if (!view->every && get_long(desc + PD_GROUP) != view->owner) return;
    module_name(get_long(desc + PD_MODULE), name);
    printf("%3u %3u", (unsigned int)pid, (unsigned int)get_word(desc + PD_PARENT));
    if (view->regular) {
        print_regular(desc, &view->now);
        print_module_io(desc, name);
        if (view->alternate) {
            fputs("\015       ", stdout);
            print_alternate(desc);
        }
    } else {
        print_alternate(desc);
        print_module_io(desc, name);
    }
    putchar('\015');
}

//-------------------------------------------------------------------------------------------------
// Function:    sort_pids
// Description: Sort the process IDs of the command line in ascending order.
// Parameter:   struct options *options                 command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void sort_pids(struct options *options)
{
    int index;
    int slot;
    process_id pid;

    for (index = 1; index < options->pid_count; ++index) {
        pid = options->pids[index];
        for (slot = index; slot > 0 && options->pids[slot - 1] > pid; --slot)
            options->pids[slot] = options->pids[slot - 1];
        options->pids[slot] = pid;
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    list_processes
// Description: Print the header and the processes given on the command line or, without
//              process IDs, all processes from FIRST_LISTED on of the process block table.
// Parameter:   struct options *options                 command line options
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int list_processes(struct options *options)
{
    static unsigned char table[DBT_BYTES];
    struct view view;
    u_int32 size = sizeof table;
    uint32_t count;
    uint32_t pid;
    error_code error;
    int index;

    view.regular = !options->alternate || options->both;
    view.alternate = options->alternate || options->both;
    view.every = options->every;
    view.owner = _procs_owner();
    read_clock(&view.now);
    if (view.regular) {
        fputs(" Id PId Grp.Usr  Prior  MemSiz Sig S    CPU Time   Age Module & I/O\015", stdout);
        if (view.alternate)
            fputs("        Aging   F$calls I$calls Last      Read Written\015", stdout);
    } else {
        fputs(" Id PId Aging   F$calls I$calls Last      Read Written Module & I/O\015", stdout);
    }
    if (options->pid_count > 0) {
        sort_pids(options);
        for (index = 0; index < options->pid_count; ++index)
            show_process(options->pids[index], &view);
        return 0;
    }
    error = _os_get_prtbl(table, &size);
    if (error != 0) {
        fprintf(stderr, "procs: can't get process DBT - Error #" Q9_ERROR_FORMAT "\015",
                Q9_ERROR_ARGS(error));
        return 1;
    }
    if (size < DBT_ENTRY_BYTES || size > sizeof table) {
        fputs("procs: process DBT has an invalid size\015", stderr);
        return 1;
    }
    count = get_word(table);
    if (count > size / DBT_ENTRY_BYTES - 1) count = size / DBT_ENTRY_BYTES - 1;
    for (pid = FIRST_LISTED; pid <= count; ++pid)
        if (get_long(table + pid * DBT_ENTRY_BYTES) != 0) show_process(pid, &view);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and process IDs and print the process list.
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

    memset(&options, 0, sizeof options);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (*text == '-') {
            while (*++text) {
                if (*text == '?') { usage(); return 0; }
                if (*text == 'a') options.alternate = 1;
                else if (*text == 'e') options.every = 1;
                else if (*text == 'b') options.both = 1;
                else {
                    usage();
                    fprintf(stderr, "procs: unknown option '%c'\015", *text);
                    return 1;
                }
            }
        } else if (*text >= '0' && *text <= '9') {
            value = atoi(text);
            if (value <= 0 || value > PID_MAX) {
                fprintf(stderr, "procs: invalid process id %s\015", text);
                return 1;
            }
            if (options.pid_count == MAX_PIDS) {
                fputs("procs: too many process ids\015", stderr);
                return 1;
            }
            options.pids[options.pid_count++] = (process_id)value;
        } else {
            usage();
            fputs("procs: no parameters recognized\015", stderr);
            return 1;
        }
    }
    return list_processes(&options);
}

#endif /* native process adapters */
