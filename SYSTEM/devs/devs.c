//-------------------------------------------------------------------------------------------------
// File:        devs.c
//
// Description: Display the system device table: device, driver and file manager names, static
//              storage and use count of every entry.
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
// 26-12-06| 0.20| 68k: copy the device table with Q$CpyMem and list the names of the     | cla
//         |     | descriptor, driver and file manager modules                              |
// 26-12-06| 0.21| Module names end at NUL or at a high-bit character; bound the            | cla
//         |     | table copy before multiplying (review)                                   |
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <module.h>
#ifdef __Q9_NATIVE64__
#include "abi.h"
#else
#include <setsys.h>
#endif
#include "../../include/q9_error.h"

#if !defined(__Q9_X86__) && !defined(__Q9_NATIVE64__)
#define GETSYS_READ     0x80000000U  // _getsys(): read (not set) the system global
#define GETSYS_WORD     2            // _getsys(): size of a word value
#define GETSYS_LONG     4            // _getsys(): size of a long value
#define TABLE_BYTES     4096         // buffer for the copy of the device table
#define NAME_SIZE       32           // buffer for a module name (with NUL)
#define NAME_END_BIT    0x80         // high bit set: last character of a module name
#define NAME_CHAR_MASK  0x7f         // character bits of a module name byte
#define SYSTEM_MEMORY   0            // owner process ID 0 makes Q$CpyMem read system memory

// Fields of a device table entry, as byte offsets into the entry.
#define ENTRY_DRIVER    0            // address of the driver module
#define ENTRY_STATIC    4            // address of the static storage of the driver
#define ENTRY_DESC      8            // address of the device descriptor module
#define ENTRY_FMGR      12           // address of the file manager module
#define ENTRY_USERS     16           // use count (word)
#define ENTRY_MIN_SIZE  18           // smallest entry that holds the fields above

// Q$CpyMem: copy memory owned by another process (here: the system); wrapper in devs_cpymem.a.
extern error_code _devs_cpymem(u_int16 owner_pid, u_int32 count, void *src, void *dst);

// The device table is copied into this buffer.
static unsigned char table_copy[TABLE_BYTES];
#endif

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    devs [<opts>]\015", stdout);
#ifdef __Q9_NATIVE64__
    fputs("Purpose:  list initialized devices\015", stdout);
    fputs("Options:\015     -a  include idle descriptors and selectors\015", stdout);
    fputs("     -?  show this help message\015", stdout);
#else
    fputs("Purpose:  show system device table entries\015", stdout);
    fputs("Options:\015     -?  show this help message\015", stdout);
#endif
}

#ifdef __Q9_NATIVE64__
static int list_devices(int all)
{
    struct q9a_device_info device;
    int cursor = 0;
    fputs("Device     Driver     Manager    Paths  Refs  Attach  Status\015", stdout);
    while ((cursor = q9_device_next(cursor, &device)) > 0) {
        if (!all && !device.active) continue;
        printf("%-10s %-10s %-10s %5u %5u %7u  %s\015",
               device.name, device.driver[0] ? device.driver : "-", device.manager,
               device.paths, device.references, device.attachments,
               device.selector ? "Selector" : device.active ? "Active" : "Idle");
    }
    if (cursor < 0) {
        fprintf(stderr, "devs: device query failed, error %d\015", -cursor);
        return 1;
    }
    return 0;
}
#elif !defined(__Q9_X86__)
//-------------------------------------------------------------------------------------------------
// Function:    get_long
// Description: Read a big-endian 32-bit value from the copied table.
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
    if (_devs_cpymem(SYSTEM_MEMORY, sizeof header, (void *)address, &header) != 0) return;
    if (header._msync != MODSYNC || header._mname >= header._msize) return;
    length = header._msize - header._mname;
    if (length > NAME_SIZE - 1) length = NAME_SIZE - 1;
    if (_devs_cpymem(SYSTEM_MEMORY, length, (void *)(address + header._mname), name) != 0) {
        strcpy(name, "?");
        return;
    }
    terminate_name(name, length);
}

//-------------------------------------------------------------------------------------------------
// Function:    list_devices
// Description: Copy the device table from system memory and print one line per used entry
//              (driver set, use count not 0): device (descriptor) name, driver name, file
//              manager name, static storage address of the driver and use count.
// Parameter:   void                                    no parameter
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int list_devices(void)
{
    int count;
    int entry_size;
    uint32_t table_address;
    error_code error;
    int index;
    const unsigned char *entry;
    unsigned int users;
    char device[NAME_SIZE];
    char driver[NAME_SIZE];
    char manager[NAME_SIZE];

    count = _getsys(D_DevCnt, (int)(GETSYS_READ | GETSYS_WORD));
    entry_size = _getsys(D_DevSiz, (int)(GETSYS_READ | GETSYS_WORD));
    table_address = (uint32_t)_getsys(D_DevTbl, (int)(GETSYS_READ | GETSYS_LONG));
    if (count <= 0 || entry_size < ENTRY_MIN_SIZE || table_address == 0) {
        fputs("devs: can't get the system device table\015", stderr);
        return 1;
    }
    if (count > TABLE_BYTES / entry_size) count = TABLE_BYTES / entry_size;
    error = _devs_cpymem(SYSTEM_MEMORY, (u_int32)(count * entry_size), (void *)table_address,
                         table_copy);
    if (error != 0) {
        fprintf(stderr, "devs: can't copy the device table - Error #" Q9_ERROR_FORMAT "\015",
                Q9_ERROR_ARGS(error));
        return 1;
    }
    printf("Device table (%d devices max)\015", count);
    fputs("  Device     Driver    File Mgr   Data Ptr  Links\015", stdout);
    fputs("---------- ---------- ---------- --------- ------\015", stdout);
    for (index = 0; index < count; ++index) {
        entry = table_copy + index * entry_size;
        users = ((unsigned int)entry[ENTRY_USERS] << 8) | entry[ENTRY_USERS + 1];
        if (get_long(entry + ENTRY_DRIVER) == 0 || users == 0) continue;   // free entry
        module_name(get_long(entry + ENTRY_DESC), device);
        module_name(get_long(entry + ENTRY_DRIVER), driver);
        module_name(get_long(entry + ENTRY_FMGR), manager);
        printf("%-10s %-10s %-10s ", device, driver, manager);
        printf("$%08x %6u\015", (unsigned int)get_long(entry + ENTRY_STATIC), users);
    }
    return 0;
}
#endif

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Print the address of the device list (Q9/x86) or the entries of the device
//              table (Q9/68k).
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
#ifdef __Q9_NATIVE64__
    int all = 0;
#endif
    while (--argc > 0) {
        ++argv;
#ifdef __Q9_NATIVE64__
        if (strcmp(*argv, "-a") == 0) {
            all = 1;
            continue;
        }
#endif
        if (strcmp(*argv, "-?") == 0) {
            usage();
            return 0;
        }
        if (**argv == '-')
            fprintf(stderr, "devs: unrecognized option '%c'\015", (*argv)[1]);
        else
            fprintf(stderr, "devs: unexpected argument '%s'\015", *argv);
        return 1;
    }
#ifdef __Q9_X86__
    {
        u_int32 address;
        error_code error = q9_x86_device_list(&address);
        if (error) {
            fprintf(stderr, "devs: can't get device list - Error #" Q9_ERROR_FORMAT "\015",
                    Q9_ERROR_ARGS(error));
            return 1;
        }
        printf("Device list address: $%08x\015", (unsigned int)address);
        return 0;
    }
#elif defined(__Q9_NATIVE64__)
    return list_devices(all);
#else
    return list_devices();
#endif
}
