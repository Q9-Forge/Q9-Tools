//-------------------------------------------------------------------------------------------------
// File:        df.c
//
// Description: Report file system disk space usage (UNIX df) for the attached RBF devices or
//              the devices of the named files: size, used, available, use percentage, in KiB,
//              human-readable form or POSIX format. Sizes come from sector 0 and the allocation
//              map of the raw device (as SYSTEM/free reads them).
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
#include <sg_codes.h>

#define MAX_DEVICES     32      // devices reported at most
#define TABLE_BYTES     4096    // buffer for the copy of the device table
#define ENTRY_DRIVER    0       // device table entry: address of the driver module
#define ENTRY_DESC      8       // address of the device descriptor module
#define ENTRY_FMGR      12      // address of the file manager module
#define ENTRY_USERS     16      // use count (word)
#define ENTRY_MIN_SIZE  18      // smallest entry that holds the fields above
#define SECTOR0_READ    128     // bytes of sector 0 that hold the fields used here
#define DD_TOT          0x00    // total sectors, 24 bits
#define DD_MAP          0x04    // bytes in the allocation map, 16 bits
#define DD_BIT          0x06    // sectors per cluster (one map bit), 16 bits
#define DD_LSNSIZE      0x68    // logical sector size, 16 bits (0 on old media: 256)
#define DEFAULT_LSNSIZE 256
#define MAP_BUFFER      4096    // bytes of the allocation map read at once

extern int _gs_devn(int path, char *name);

// Space of one device in KiB.
struct space {
    uint32_t total;             // size
    uint32_t used;              // used
    uint32_t available;         // free
};

// Command line options.
struct options {
    int human;                  // -h
    int posix;                  // -P
    int types;                  // -T
};

static struct options options;
static unsigned char device_table[TABLE_BYTES];
static unsigned char map_buffer[MAP_BUFFER];

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    df [-hkPT] [file ...]" U_NL, stdout);
    fputs("Purpose:  report file system disk space usage (default: all attached RBF devices)"
          U_NL, stdout);
    fputs("     -h   print sizes in human readable format (e.g., 1K 234M 2G)" U_NL, stdout);
    fputs("     -k   sizes in 1K blocks (default)" U_NL, stdout);
    fputs("     -P   use the POSIX output format" U_NL, stdout);
    fputs("     -T   print the file system type" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    read_space
// Description: Read size and free space of an RBF device from sector 0 and its allocation map.
// Parameter:   const char *device                      device name without '/' (e.g. "dd")
//              struct space *space                     receives the sizes
// Return:      error_code                              0 on success
//-------------------------------------------------------------------------------------------------
static error_code read_space(const char *device, struct space *space)
{
    unsigned char s0[SECTOR0_READ];
    char raw[U_NAME_MAX + 4];
    path_id path;
    error_code error;
    u_int32 count;
    uint32_t total_sectors;
    uint32_t map_bytes;
    uint32_t cluster;
    uint32_t sector_size;
    uint32_t clusters;
    uint32_t free_clusters = 0;
    uint32_t done = 0;
    uint32_t bit_index = 0;
    uint32_t index;
    int bit;

    sprintf(raw, "/%s@", device);
    error = _os_open(raw, FAM_READ, &path);
    if (error != 0) return error;
    count = SECTOR0_READ;
    error = _os_read(path, s0, &count);
    if (error == 0 && count < SECTOR0_READ) error = 1;
    if (error != 0) {
        _os_close(path);
        return error;
    }
    total_sectors = ((uint32_t)s0[DD_TOT] << 16) | ((uint32_t)s0[DD_TOT + 1] << 8) | s0[DD_TOT + 2];
    map_bytes = u_word(s0 + DD_MAP);
    cluster = u_word(s0 + DD_BIT);
    sector_size = u_word(s0 + DD_LSNSIZE);
    if (sector_size == 0) sector_size = DEFAULT_LSNSIZE;
    if (total_sectors == 0 || cluster == 0 || map_bytes == 0) {
        _os_close(path);
        return 1;
    }
    clusters = (total_sectors + cluster - 1) / cluster;
    error = _os_seek(path, sector_size);
    while (error == 0 && done < map_bytes && bit_index < clusters) {
        count = MAP_BUFFER;
        if (count > map_bytes - done) count = map_bytes - done;
        error = _os_read(path, map_buffer, &count);
        if (error != 0 || count == 0) break;
        for (index = 0; index < count && bit_index < clusters; ++index) {
            for (bit = 7; bit >= 0 && bit_index < clusters; --bit) {
                if (!(map_buffer[index] & (1 << bit))) ++free_clusters;
                ++bit_index;
            }
        }
        done += count;
    }
    _os_close(path);
    if (error != 0) return error;
    // KiB = sectors * sector size / 1024; sector sizes are multiples of 256
    space->total = total_sectors / 4 * (sector_size / 256) + total_sectors % 4 * sector_size / U_KILO;
    space->available = free_clusters * cluster / 4 * (sector_size / 256) +
                       free_clusters * cluster % 4 * sector_size / U_KILO;
    space->used = space->total > space->available ? space->total - space->available : 0;
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_header
// Description: Print the column titles.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_header(void)
{
    printf("%-14s", "Filesystem");
    if (options.types) printf(" %-5s", "Type");
    if (options.human) printf(" %6s %6s %6s %4s", "Size", "Used", "Avail", "Use%");
    else if (options.posix) printf(" %10s %10s %10s %8s", "1024-blocks", "Used", "Available", "Capacity");
    else printf(" %10s %10s %10s %4s", "1K-blocks", "Used", "Available", "Use%");
    fputs(" Mounted on" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_device
// Description: Print the line of one device.
// Parameter:   const char *device                      device name without '/'
//              const char *manager                     file manager name (for -T)
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int print_device(const char *device, const char *manager)
{
    struct space space;
    error_code error = read_space(device, &space);
    char name[U_NAME_MAX + 2];
    char total[16];
    char used[16];
    char available[16];
    uint32_t percent;

    if (error != 0) {
        sprintf(name, "/%s", device);
        u_fail("df", "cannot read", name, (int)error);
        return 1;
    }
    percent = space.total == 0 ? 0 : (space.used * 100 + space.total - 1) / space.total;
    if (space.total > 42949672) percent = (space.used + space.total / 100 - 1) / (space.total / 100);
    sprintf(name, "/%s", device);
    printf("%-14s", name);
    if (options.types) printf(" %-5s", manager);
    if (options.human) {
        u_human(space.total > 4194303 ? 0xFFFFFFFFU : space.total * U_KILO, total);
        u_human(space.used > 4194303 ? 0xFFFFFFFFU : space.used * U_KILO, used);
        u_human(space.available > 4194303 ? 0xFFFFFFFFU : space.available * U_KILO, available);
        printf(" %6s %6s %6s %3u%%", total, used, available, (unsigned int)percent);
    } else if (options.posix) {
        printf(" %10u %10u %10u %7u%%", (unsigned int)space.total, (unsigned int)space.used,
               (unsigned int)space.available, (unsigned int)percent);
    } else {
        printf(" %10u %10u %10u %3u%%", (unsigned int)space.total, (unsigned int)space.used,
               (unsigned int)space.available, (unsigned int)percent);
    }
    printf(" %s" U_NL, name);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    list_all
// Description: Print every attached device whose file manager is RBF.
// Parameter:   void                                    no parameter
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int list_all(void)
{
    int count = _getsys(D_DevCnt, (int)(U_GETSYS_READ | U_GETSYS_WORD));
    int entry_size = _getsys(D_DevSiz, (int)(U_GETSYS_READ | U_GETSYS_WORD));
    uint32_t table = (uint32_t)_getsys(D_DevTbl, (int)(U_GETSYS_READ | U_GETSYS_LONG));
    const unsigned char *entry;
    char device[U_NAME_MAX];
    char manager[U_NAME_MAX];
    char seen[MAX_DEVICES][U_NAME_MAX];
    int seen_count = 0;
    int index;
    int other;
    int duplicate;
    int status = 0;

    if (count <= 0 || entry_size < ENTRY_MIN_SIZE || table == 0) {
        fputs("df: can't get the system device table" U_NL, stderr);
        return 1;
    }
    if (count > TABLE_BYTES / entry_size) count = TABLE_BYTES / entry_size;
    if (_unix_cpymem(U_SYSTEM_MEMORY, (u_int32)(count * entry_size), (void *)table, device_table) != 0) {
        fputs("df: can't copy the device table" U_NL, stderr);
        return 1;
    }
    print_header();
    for (index = 0; index < count && seen_count < MAX_DEVICES; ++index) {
        entry = device_table + index * entry_size;
        if (u_long(entry + ENTRY_DRIVER) == 0 || u_word(entry + ENTRY_USERS) == 0) continue;
        u_module_name(u_long(entry + ENTRY_FMGR), manager);
        if (strcmp(manager, "rbf") != 0 && strcmp(manager, "RBF") != 0 && strcmp(manager, "Rbf") != 0)
            continue;
        u_module_name(u_long(entry + ENTRY_DESC), device);
        duplicate = 0;
        for (other = 0; other < seen_count; ++other)
            if (strcmp(seen[other], device) == 0) duplicate = 1;
        if (duplicate) continue;
        strcpy(seen[seen_count++], device);
        if (print_device(device, "RBF") != 0) status = 1;
    }
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    device_of
// Description: Device of a path: its first component if it is absolute, otherwise the device
//              of the current data directory.
// Parameter:   const char *path                        file or device
//              char *device                            receives the device name without '/'
// Return:      int                                     1 on success, 0 if unknown
//-------------------------------------------------------------------------------------------------
static int device_of(const char *path, char *device)
{
    path_id handle;
    int length = 0;

    if (*path == '/') {
        ++path;
        while (*path && *path != '/' && *path != '@' && length < U_NAME_MAX - 1)
            device[length++] = *path++;
        device[length] = 0;
        return length > 0;
    }
    if (_os_open(".", FAM_READ | FAM_DIR, &handle) != 0) return 0;
    length = _gs_devn(handle, device) == 0;
    _os_close(handle);
    if (length) u_terminate_name(device, U_NAME_MAX - 1);
    return length;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and report all devices or those of the named files.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error, 2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *text;
    char device[U_NAME_MAX];
    int names = 0;
    int status = 0;
    int arg;

    memset(&options, 0, sizeof options);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] != '-' || text[1] == 0) continue;
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'h': options.human = 1; break;
            case 'k': options.human = 0; break;
            case 'P': options.posix = 1; break;
            case 'T': options.types = 1; break;
            default: return u_bad_option("df", *text);
            }
        }
    }
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] == '-' && text[1] != 0) continue;
        if (names++ == 0) print_header();
        if (!device_of(text, device)) {
            u_fail("df", "cannot find the device of", text, 0);
            status = 1;
            continue;
        }
        if (print_device(device, "RBF") != 0) status = 1;
    }
    if (names == 0) return list_all();
    return status;
}
