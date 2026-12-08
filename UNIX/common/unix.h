//-------------------------------------------------------------------------------------------------
// File:        unix.h
//
// Description: Helpers shared by the UNIX tools: big-endian access to copied memory, dates
//              from day numbers, user names from /dd/SYS/password, sizes in human-readable
//              form, path joining and error messages. With UNIX_PROCESSES defined before the
//              include, also the process descriptor access used by ps, who and uptime (needs
//              common/unix_svc.a in the link).
//              All functions are static: every tool includes this file once.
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

#ifndef Q9_UNIX_H
#define Q9_UNIX_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <modes.h>
#include "../../include/q9_error.h"

#define U_NL            "\015"          // end of an output line on Q9
#define U_PATH_MAX      256             // longest path the tools build
#define U_NAME_MAX      32              // longest user or module name (with NUL)
#define U_PASSWORD_FILE "/dd/SYS/password"
#define U_KILO          1024U           // bytes of a kilobyte

static const char *const u_month_names[12] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};
static const char *const u_day_names[7] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };

//-------------------------------------------------------------------------------------------------
// Function:    u_word
// Description: Read a big-endian 16-bit value from a copied memory area.
// Parameter:   const unsigned char *p                  first of the 2 bytes
// Return:      uint32_t                                value
//-------------------------------------------------------------------------------------------------
static uint32_t u_word(const unsigned char *p)
{
    return ((uint32_t)p[0] << 8) | p[1];
}

//-------------------------------------------------------------------------------------------------
// Function:    u_long
// Description: Read a big-endian 32-bit value from a copied memory area.
// Parameter:   const unsigned char *p                  first of the 4 bytes
// Return:      uint32_t                                value
//-------------------------------------------------------------------------------------------------
static uint32_t u_long(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

//-------------------------------------------------------------------------------------------------
// Function:    u_day_to_date
// Description: Convert a day number (Julian day as kept by the system) to year, month and day
//              of the Gregorian calendar.
// Parameter:   int32_t day                             day number
//              int *year                               receives the year
//              int *month                              receives the month 1..12
//              int *mday                               receives the day 1..31
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void u_day_to_date(int32_t day, int *year, int *month, int *mday)
{
    int32_t l = day + 68569;
    int32_t n = 4 * l / 146097;
    int32_t i;
    int32_t j;

    l = l - (146097 * n + 3) / 4;
    i = 4000 * (l + 1) / 1461001;
    l = l - 1461 * i / 4 + 31;
    j = 80 * l / 2447;
    *mday = (int)(l - 2447 * j / 80);
    l = j / 11;
    *month = (int)(j + 2 - 12 * l);
    *year = (int)(100 * (n - 49) + i + l);
}

//-------------------------------------------------------------------------------------------------
// Function:    u_date_to_day
// Description: Convert a Gregorian date to its day number (inverse of u_day_to_date).
// Parameter:   int year                                year
//              int month                               month 1..12
//              int mday                                day 1..31
// Return:      int32_t                                 day number
//-------------------------------------------------------------------------------------------------
static int32_t u_date_to_day(int year, int month, int mday)
{
    int32_t a = (14 - month) / 12;
    int32_t y = (int32_t)year + 4800 - a;
    int32_t m = (int32_t)month + 12 * a - 3;

    return mday + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_weekday
// Description: Day of the week of a day number.
// Parameter:   int32_t day                             day number
// Return:      int                                     0 Sunday ... 6 Saturday
//-------------------------------------------------------------------------------------------------
static int u_weekday(int32_t day)
{
    return (int)((day + 1) % 7);
}

//-------------------------------------------------------------------------------------------------
// Function:    u_password_field
// Description: Copy field number index (0 = name) of a password file line.
// Parameter:   const char *line                        line "name,password,g.u,prio,..."
//              int index                               field number
//              char *out                               receives the field
//              int size                                size of out
// Return:      int                                     1 if the field exists, else 0
//-------------------------------------------------------------------------------------------------
static int u_password_field(const char *line, int index, char *out, int size)
{
    int length = 0;

    while (index > 0 && *line) {
        if (*line++ == ',') --index;
    }
    if (index > 0) return 0;
    while (*line && *line != ',' && *line != '\015' && *line != '\012' && length < size - 1)
        out[length++] = *line++;
    out[length] = 0;
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_user_name
// Description: Name of a user from the password file; "group.user" if there is no entry.
// Parameter:   unsigned int group                      group number
//              unsigned int user                       user number
//              char *out                               receives the name (U_NAME_MAX bytes)
// Return:      int                                     1 if a name was found, else 0
//-------------------------------------------------------------------------------------------------
static int u_user_name(unsigned int group, unsigned int user, char *out)
{
    FILE *file;
    char line[256];
    char owner[24];
    char wanted[24];

    sprintf(wanted, "%u.%u", group, user);
    file = fopen(U_PASSWORD_FILE, "r");
    if (file != NULL) {
        while (fgets(line, sizeof line, file) != NULL) {
            if (u_password_field(line, 2, owner, sizeof owner) && strcmp(owner, wanted) == 0) {
                u_password_field(line, 0, out, U_NAME_MAX);
                fclose(file);
                return 1;
            }
        }
        fclose(file);
    }
    strcpy(out, wanted);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_user_owner
// Description: Group and user number of a user name ("name" from the password file or a number
//              "group.user").
// Parameter:   const char *name                        user name or "group.user"
//              unsigned int *group                     receives the group number
//              unsigned int *user                      receives the user number
// Return:      int                                     1 if found, else 0
//-------------------------------------------------------------------------------------------------
static int u_user_owner(const char *name, unsigned int *group, unsigned int *user)
{
    FILE *file;
    char line[256];
    char field[U_NAME_MAX];
    const char *dot;

    dot = strchr(name, '.');
    if (*name >= '0' && *name <= '9' && dot != NULL) {
        *group = (unsigned int)atoi(name);
        *user = (unsigned int)atoi(dot + 1);
        return 1;
    }
    file = fopen(U_PASSWORD_FILE, "r");
    if (file == NULL) return 0;
    while (fgets(line, sizeof line, file) != NULL) {
        if (u_password_field(line, 0, field, sizeof field) && strcmp(field, name) == 0 &&
            u_password_field(line, 2, field, sizeof field) && (dot = strchr(field, '.')) != NULL) {
            *group = (unsigned int)atoi(field);
            *user = (unsigned int)atoi(dot + 1);
            fclose(file);
            return 1;
        }
    }
    fclose(file);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_human
// Description: Format a size in bytes as ls -h does: up to 1023 as is, then with K, M or G
//              and one decimal below 10 (rounded up).
// Parameter:   uint32_t bytes                          size in bytes
//              char *out                               receives the text (at least 8 bytes)
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void u_human(uint32_t bytes, char *out)
{
    const char *units = "KMG";
    uint32_t whole;
    uint32_t tenths;
    uint32_t divisor = U_KILO;
    int unit = 0;

    if (bytes < U_KILO) {
        sprintf(out, "%u", (unsigned int)bytes);
        return;
    }
    while (unit < 2 && bytes / divisor >= U_KILO) {
        divisor *= U_KILO;
        ++unit;
    }
    whole = bytes / divisor;
    if (whole < 10) {
        tenths = (uint32_t)(((bytes % divisor) / (divisor / U_KILO) * 10 + U_KILO - 1) / U_KILO);
        if (tenths >= 10) {
            ++whole;
            tenths = 0;
        }
        if (whole < 10) {
            sprintf(out, "%u.%u%c", (unsigned int)whole, (unsigned int)tenths, units[unit]);
            return;
        }
    } else if (bytes % divisor != 0) {
        ++whole;
    }
    sprintf(out, "%u%c", (unsigned int)whole, units[unit]);
}

//-------------------------------------------------------------------------------------------------
// Function:    u_join
// Description: Build "directory/name" (just name for directory "." or an empty directory).
// Parameter:   char *out                               receives the path (U_PATH_MAX bytes)
//              const char *directory                   directory
//              const char *name                        entry name
// Return:      int                                     1 on success, 0 if the path is too long
//-------------------------------------------------------------------------------------------------
static int u_join(char *out, const char *directory, const char *name)
{
    size_t length = strlen(directory);

    if (length == 0) {
        if (strlen(name) >= U_PATH_MAX) return 0;
        strcpy(out, name);
        return 1;
    }
    if (length + strlen(name) + 2 > U_PATH_MAX) return 0;
    strcpy(out, directory);
    if (out[length - 1] != '/') out[length++] = '/';
    strcpy(out + length, name);
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_base
// Description: Last component of a path.
// Parameter:   const char *path                        path
// Return:      const char *                            pointer into path
//-------------------------------------------------------------------------------------------------
static const char *u_base(const char *path)
{
    const char *slash = strrchr(path, '/');
    return slash != NULL && slash[1] != 0 ? slash + 1 : path;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_open_error
// Description: Error code of opening a file (the C library keeps no errno): the open is
//              repeated with the system call, as a file and then as a directory.
// Parameter:   const char *name                        file name
// Return:      int                                     error code, 0 if it opens now
//-------------------------------------------------------------------------------------------------
static int u_open_error(const char *name)
{
    path_id path;
    error_code error = _os_open(name, FAM_READ, &path);

    if (error != 0) error = _os_open(name, FAM_READ | FAM_DIR, &path);
    if (error == 0) _os_close(path);
    return (int)error;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_fail
// Description: Print "tool: text 'name': error #ggg:nnn" to standard error; without an error
//              code (0) the code is determined by opening name again (u_open_error).
// Parameter:   const char *tool                        tool name
//              const char *text                        what failed
//              const char *name                        file or other object
//              int code                                error code, 0 to determine it
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void u_fail(const char *tool, const char *text, const char *name, int code)
{
    unsigned int value = (unsigned int)(code != 0 ? code : u_open_error(name));

    if (value == 0) fprintf(stderr, "%s: %s '%s'" U_NL, tool, text, name);
    else fprintf(stderr, "%s: %s '%s': error #" Q9_ERROR_FORMAT U_NL, tool, text, name,
                 Q9_ERROR_ARGS(value));
}

//-------------------------------------------------------------------------------------------------
// Function:    u_bad_option
// Description: Report an unknown option and point to -?.
// Parameter:   const char *tool                        tool name
//              int option                              option character
// Return:      int                                     2 (exit status for a usage error)
//-------------------------------------------------------------------------------------------------
static int u_bad_option(const char *tool, int option)
{
    fprintf(stderr, "%s: invalid option -- '%c'" U_NL "Try '%s -?' for more information." U_NL,
            tool, option, tool);
    return 2;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_mode_string
// Description: UNIX style mode "drwxr-xr-x" of a Q9 mode word: user = owner bits, other =
//              public bits; group = group bits where the target has them, otherwise the owner
//              bits (the owner permissions apply to the whole group of the owner).
// Parameter:   unsigned int mode                       mode word from stat()
//              char *out                               receives the text (11 bytes)
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void u_mode_string(unsigned int mode, char *out)
{
    out[0] = (char)((mode & S_IFDIR) ? 'd' : '-');
    out[1] = (char)((mode & S_IREAD) ? 'r' : '-');
    out[2] = (char)((mode & S_IWRITE) ? 'w' : '-');
    out[3] = (char)((mode & S_IEXEC) ? 'x' : '-');
#ifdef S_IGREAD
    out[4] = (char)((mode & S_IGREAD) ? 'r' : '-');
    out[5] = (char)((mode & S_IGWRITE) ? 'w' : '-');
    out[6] = (char)((mode & S_IGEXEC) ? 'x' : '-');
#else
    out[4] = out[1];
    out[5] = out[2];
    out[6] = out[3];
#endif
    out[7] = (char)((mode & S_IOREAD) ? 'r' : '-');
    out[8] = (char)((mode & S_IOWRITE) ? 'w' : '-');
    out[9] = (char)((mode & S_IOEXEC) ? 'x' : '-');
    out[10] = 0;
}

#ifdef UNIX_PROCESSES
#include <types.h>
#include <process.h>
#include <module.h>
#include <setsys.h>

// Wrappers in common/unix_svc.a.
extern error_code _unix_cpymem(u_int16 owner_pid, u_int32 count, void *src, void *dst);
extern error_code _unix_devname(u_int16 system_path, char *name);
extern u_int32 _unix_owner(void);
extern u_int32 _unix_pid(void);

#define U_DESC_BYTES    1024    // bytes copied of a process descriptor
#define U_DBT_BYTES     4096    // buffer for the process descriptor block table
#define U_DBT_ENTRY     4       // bytes of a block table entry
#define U_FIRST_PID     2       // first process ID listed (1 is the system process)
#define U_MAX_PIDS      256     // process IDs handled at most
#define U_SYSTEM_MEMORY 0       // owner process ID 0 makes Q$CpyMem read system memory
#define U_NAME_END_BIT  0x80    // high bit set: last character of a module name
#define U_NAME_CHARS    0x7f    // character bits of a module name byte
#define U_GETSYS_READ   0x80000000U // _getsys(): read (not set) the system global
#define U_GETSYS_WORD   2       // _getsys(): size of a word value
#define U_GETSYS_LONG   4       // _getsys(): size of a long value
#define U_SYS_TICKS_SEC 0x0028  // system global: ticks per second (word)
#define U_SYS_JULIAN    0x0030  // system global: day number of today (long)
#define U_SYS_TO_MIDNT  0x0034  // system global: seconds left until midnight (long)
#define U_SECONDS_DAY   86400   // seconds of a day
#define U_LAST_UNSET    2444239 // start day numbers up to this one (before 1980) count as unset
#define U_DAY_OFFSET    1       // system day number + 1 = Julian day number (u_day_to_date)
#define U_ERR_BPRCID    224     // QErr$BPrcID: no process with this ID

// Fields of a process descriptor, byte offsets into the copy (see SYSTEM/procs).
#define U_PD_ID         0x000   // process ID (word)
#define U_PD_PARENT     0x002   // parent process ID (word)
#define U_PD_GROUP      0x014   // group number of the owner (word)
#define U_PD_USER       0x016   // user number of the owner (word)
#define U_PD_PRIORITY   0x018   // priority (word)
#define U_PD_QUEUE      0x020   // queue letter: * current, a active, w waiting, s sleeping ...
#define U_PD_MODULE     0x038   // address of the primary module (long)
#define U_PD_PATHS      0x168   // path table: system path numbers of paths 0, 1, 2 (words)
#define U_PD_BLOCKS     0x228   // sizes of the allocated memory blocks (32 longs)
#define U_PD_TICKS_1    0x2B4   // CPU ticks, user state
#define U_PD_TICKS_2    0x2B8   // CPU ticks, system state
#define U_PD_START_DAY  0x2BC   // day number of the process start (long)
#define U_PD_START_SEC  0x2C0   // second of the day of the process start (long)
#define U_PD_MEM_LIST   0x2D8   // address of the memory block list (long, 0 = none)
#define U_PD_DATA_SIZE  0x330   // size of the data area (long); the last field read
#define U_MEM_BLOCKS    32      // entries of the block size table
#define U_MEM_LIST      256     // bytes of one block of the memory list
#define U_MEM_NEXT      4       // address of the next block
#define U_MEM_FIRST     8       // offset of the first (address, size) entry
#define U_MEM_ENTRY     8       // bytes of an entry
#define U_MEM_LIMIT     64      // blocks followed at most

// One process, as the tools use it.
struct u_process {
    unsigned int pid;           // process ID
    unsigned int ppid;          // parent process ID
    unsigned int group;         // group number of the owner
    unsigned int user;          // user number of the owner
    unsigned int priority;      // priority
    char state;                 // queue letter
    uint32_t ticks;             // CPU ticks (user + system)
    uint32_t memory;            // memory in bytes
    int32_t start_day;          // day number of the start, 0 if unknown
    int32_t start_second;       // second of the day of the start
    char module[U_NAME_MAX];    // name of the primary module
    char tty[U_NAME_MAX];       // device of the standard input, "?" if none
};

// Buffers of the process functions (file scope: the compiler keeps static locals as globals).
static unsigned char u_desc[U_DESC_BYTES];          // copy of a process descriptor
static unsigned char u_mem_list[U_MEM_LIST];        // one block of a memory list
static unsigned char u_dbt[U_DBT_BYTES];            // copy of the process block table
static unsigned int u_session_pids[U_MAX_PIDS];     // u_sessions: all process IDs
static struct u_process *u_session_all;             // u_sessions: all processes (malloc)

// System clock.
struct u_clock {
    int32_t day;                // day number of today
    int32_t second;             // second of the day
    int32_t ticks_per_second;   // tick rate, 0 if unknown
};

//-------------------------------------------------------------------------------------------------
// Function:    u_terminate_name
// Description: Terminate a name copied from memory at NUL or at the character with the high
//              bit set; without either the name is cut after length bytes.
// Parameter:   char *name                              copied bytes, NUL is written here
//              u_int32 length                          number of copied bytes
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void u_terminate_name(char *name, u_int32 length)
{
    u_int32 index;
    unsigned char byte;

    for (index = 0; index < length; ++index) {
        byte = (unsigned char)name[index];
        if (byte == 0) return;
        if (byte & U_NAME_END_BIT) {
            name[index] = (char)(byte & U_NAME_CHARS);
            name[index + 1] = 0;
            return;
        }
    }
    name[length] = 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_module_name
// Description: Name of a module in system memory.
// Parameter:   uint32_t address                        address of the module header (0 = none)
//              char *name                              receives the name (U_NAME_MAX bytes)
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void u_module_name(uint32_t address, char *name)
{
    mh_com header;
    u_int32 length;

    strcpy(name, address == 0 ? "<none>" : "?");
    if (address == 0) return;
    if (_unix_cpymem(U_SYSTEM_MEMORY, sizeof header, (void *)address, &header) != 0) return;
    if (header._msync != MODSYNC || header._mname >= header._msize) return;
    length = header._msize - header._mname;
    if (length > U_NAME_MAX - 1) length = U_NAME_MAX - 1;
    if (_unix_cpymem(U_SYSTEM_MEMORY, length, (void *)(address + header._mname), name) != 0) {
        strcpy(name, "?");
        return;
    }
    u_terminate_name(name, length);
}

//-------------------------------------------------------------------------------------------------
// Function:    u_read_clock
// Description: Read today's day number (as Julian day number), the second of the day and the
//              tick rate.
// Parameter:   struct u_clock *now                     receives the values
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void u_read_clock(struct u_clock *now)
{
    now->day = _getsys(U_SYS_JULIAN, (int)(U_GETSYS_READ | U_GETSYS_LONG)) + U_DAY_OFFSET;
    now->second = U_SECONDS_DAY - _getsys(U_SYS_TO_MIDNT, (int)(U_GETSYS_READ | U_GETSYS_LONG));
    now->ticks_per_second = _getsys(U_SYS_TICKS_SEC, (int)(U_GETSYS_READ | U_GETSYS_WORD));
    if (now->ticks_per_second < 0) now->ticks_per_second = 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_memory_size
// Description: Memory of a process: the sizes in its memory block list, or the block size
//              table of the descriptor when it has no list.
// Parameter:   const unsigned char *desc               copy of the process descriptor
// Return:      uint32_t                                bytes
//-------------------------------------------------------------------------------------------------
static uint32_t u_memory_size(const unsigned char *desc)
{
    unsigned char *list = u_mem_list;
    uint32_t address = u_long(desc + U_PD_MEM_LIST);
    uint32_t total = 0;
    uint32_t size;
    unsigned int offset;
    int block;

    if (address == 0) {
        for (block = 0; block < U_MEM_BLOCKS; ++block) total += u_long(desc + U_PD_BLOCKS + block * 4);
        return total;
    }
    for (block = 0; address != 0 && block < U_MEM_LIMIT; ++block) {
        if (_unix_cpymem((u_int16)u_word(desc + U_PD_ID), U_MEM_LIST, (void *)address, list) != 0)
            break;
        for (offset = U_MEM_FIRST; offset < U_MEM_LIST; offset += U_MEM_ENTRY) {
            if (u_long(list + offset) == 0) continue;
            size = u_long(list + offset + 4);
            total = size > 0xFFFFFFFFU - total ? 0xFFFFFFFFU : total + size;
        }
        address = u_long(list + U_MEM_NEXT);
    }
    return total;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_read_process
// Description: Copy the descriptor of a process and fill a u_process.
// Parameter:   unsigned int pid                        process ID
//              struct u_process *process               receives the values
//              int with_memory                         1: also sum the memory (slower)
// Return:      int                                     1 if the process exists, else 0
//-------------------------------------------------------------------------------------------------
static int u_read_process(unsigned int pid, struct u_process *process, int with_memory)
{
    unsigned char *desc = u_desc;
    u_int32 size = U_DESC_BYTES;
    uint32_t path;

    if (_os_gprdsc((process_id)pid, desc, &size) != 0) return 0;
    if (size <= U_PD_DATA_SIZE || u_word(desc + U_PD_ID) != pid) return 0;
    process->pid = pid;
    process->ppid = (unsigned int)u_word(desc + U_PD_PARENT);
    process->group = (unsigned int)u_word(desc + U_PD_GROUP);
    process->user = (unsigned int)u_word(desc + U_PD_USER);
    process->priority = (unsigned int)u_word(desc + U_PD_PRIORITY);
    process->state = desc[U_PD_QUEUE] ? (char)desc[U_PD_QUEUE] : '-';
    process->ticks = u_long(desc + U_PD_TICKS_1) + u_long(desc + U_PD_TICKS_2);
    process->memory = with_memory ? u_memory_size(desc) : 0;
    process->start_day = (int32_t)u_long(desc + U_PD_START_DAY);
    process->start_second = (int32_t)u_long(desc + U_PD_START_SEC);
    if (process->start_day <= U_LAST_UNSET) process->start_day = 0;
    else process->start_day += U_DAY_OFFSET;
    u_module_name(u_long(desc + U_PD_MODULE), process->module);
    strcpy(process->tty, "?");
    path = u_word(desc + U_PD_PATHS);
    if (path != 0) {
        memset(process->tty, 0, sizeof process->tty);
        if (_unix_devname((u_int16)path, process->tty) != 0) strcpy(process->tty, "?");
        else u_terminate_name(process->tty, U_NAME_MAX - 1);
    }
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_process_ids
// Description: IDs of all processes from U_FIRST_PID on, from the process block table.
// Parameter:   unsigned int *pids                      receives the IDs (U_MAX_PIDS entries)
// Return:      int                                     number of IDs, -1 on error
//-------------------------------------------------------------------------------------------------
static int u_process_ids(unsigned int *pids)
{
    unsigned char *table = u_dbt;
    u_int32 size = U_DBT_BYTES;
    uint32_t count;
    uint32_t pid;
    int found = 0;

    if (_os_get_prtbl(table, &size) != 0 || size < U_DBT_ENTRY || size > U_DBT_BYTES) return -1;
    count = u_word(table);
    if (count > size / U_DBT_ENTRY - 1) count = size / U_DBT_ENTRY - 1;
    for (pid = U_FIRST_PID; pid <= count && found < U_MAX_PIDS; ++pid)
        if (u_long(table + pid * U_DBT_ENTRY) != 0) pids[found++] = (unsigned int)pid;
    return found;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_is_shell
// Description: Check whether a module name is that of a command shell.
// Parameter:   const char *name                        module name
// Return:      int                                     1 for a shell, else 0
//-------------------------------------------------------------------------------------------------
static int u_is_shell(const char *name)
{
    return strcmp(name, "shell") == 0 || strcmp(name, "bash") == 0 ||
           strcmp(name, "mshell") == 0 || strcmp(name, "sh") == 0 || strcmp(name, "q9sh") == 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    u_sessions
// Description: Login sessions: shells whose parent is not a shell (the login process chained
//              into them), one per terminal.
// Parameter:   struct u_process *list                  receives the sessions (U_MAX_PIDS)
// Return:      int                                     number of sessions, -1 on error
//-------------------------------------------------------------------------------------------------
static int u_sessions(struct u_process *list)
{
    unsigned int *pids = u_session_pids;
    struct u_process *all;
    struct u_process *item;
    struct u_process *other_item;
    int count = u_process_ids(pids);
    int index;
    int other;
    int found = 0;
    int parent_shell;

    if (count < 0) return -1;
    if (u_session_all == NULL)
        u_session_all = (struct u_process *)malloc(U_MAX_PIDS * sizeof(struct u_process));
    all = u_session_all;
    if (all == NULL) return -1;
    for (index = 0; index < count; ++index) {
        item = all + index;
        if (!u_read_process(pids[index], item, 0)) item->pid = 0;
    }
    for (index = 0; index < count; ++index) {
        item = all + index;
        if (item->pid == 0 || !u_is_shell(item->module) || item->tty[0] == '?') continue;
        parent_shell = 0;
        for (other = 0; other < count; ++other) {
            other_item = all + other;
            if (other_item->pid != 0 && other_item->pid == item->ppid &&
                u_is_shell(other_item->module) && strcmp(other_item->tty, item->tty) == 0)
                parent_shell = 1;
        }
        if (parent_shell) continue;
        memcpy(list + found, item, sizeof(struct u_process));
        ++found;
    }
    return found;
}
#endif /* UNIX_PROCESSES */

#endif /* Q9_UNIX_H */
