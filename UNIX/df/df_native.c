//-------------------------------------------------------------------------------------------------
// File:        df_native.c
//
// Description: UNIX df for the 64-bit systems: size and free space of the mounted volumes, as the
//              file managers report them.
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

#include "../common/unix.h"
#include <module.h>
#include <process.h>
#include <signal.h>
#include <sg_codes.h>
#include "q9device_info.h"
#include "q9errno.h"

static struct {
    int human;                  // -h
    int posix;                  // -P
    int types;                  // -T
} options;

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    df [-hkPT] [file ...]" U_NL
          "Purpose:  report file system disk space usage (default: all volumes)" U_NL
          "     -h   print sizes in human readable format (e.g., 1K 234M 2G)" U_NL
          "     -k   sizes in 1K blocks (default)" U_NL
          "     -P   use the POSIX output format" U_NL
          "     -T   print the file system type" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    read_space
// Description: Ask a volume for its size and free space. A large volume is counted in steps.
// Parameter:   const char *name                        device or path on the volume
//              struct q9_volume_space *space           receives the result
// Return:      error_code                              0 or an OS error
//-------------------------------------------------------------------------------------------------
static error_code read_space(const char *name, struct q9_volume_space *space)
{
    path_id path;
    error_code error = _os_open(name, FAM_READ | FAM_DIR, &path);
    error_code closed;

    if (error) error = _os_open(name, FAM_READ, &path);
    if (error) return error;
    error = q9_gs_space_cached(path, space);
    while (error == Q9_ERR_EAGAIN) {
        u_int32 ticks = 1;
        error = _os_sleep(&ticks);
        if (!error) error = q9_gs_space_step(path, space);
    }
    if (error == Q9_ERR_UNKSVC) error = q9_gs_space(path, space);
    closed = _os_close(path);
    return error ? error : closed;
}

//-------------------------------------------------------------------------------------------------
// Function:    human
// Description: Format a size with three digits and a unit, rounded up.
// Parameter:   uint64_t kib                            size in KiB
//              char *out                               receives the text
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void human(uint64_t kib, char *out)
{
    static const char units[] = "KMGTP";
    uint64_t divisor = 1;
    int unit = 0;
    unsigned int tenths;

    while (unit < 4 && kib / divisor >= U_KILO) { divisor *= U_KILO; ++unit; }
    tenths = (unsigned int)((kib * 10 + divisor - 1) / divisor);
    if (unit && tenths < 100) sprintf(out, "%u.%u%c", tenths / 10, tenths % 10, units[unit]);
    else sprintf(out, "%u%c", (tenths + 9) / 10, units[unit]);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_volume
// Description: Print the line of one volume.
// Parameter:   const char *device                      device name with leading slash
//              const char *manager                     file manager, "-" if unknown
//              const struct q9_volume_space *s         size and free space
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_volume(const char *device, const char *manager, const struct q9_volume_space *s)
{
    uint64_t total = (uint64_t)s->total_units * s->bytes_per_unit / U_KILO;
    uint64_t available = (uint64_t)s->free_units * s->bytes_per_unit / U_KILO;
    uint64_t used = total > available ? total - available : 0;
    unsigned int percent = total ? (unsigned int)((used * 100 + total - 1) / total) : 0;
    char text[3][24];

    printf("%-14s", device);
    if (options.types) printf(" %-6s", manager);
    if (options.human) {
        human(total, text[0]);
        human(used, text[1]);
        human(available, text[2]);
        printf(" %6s %6s %6s", text[0], text[1], text[2]);
    } else {
        printf(" %10lu %10lu %10lu", (unsigned long)total, (unsigned long)used, (unsigned long)available);
    }
    printf(options.posix ? " %7u%% %s" U_NL : " %3u%% %s" U_NL, percent, device);
}

//-------------------------------------------------------------------------------------------------
// Function:    list_volumes
// Description: Print all volumes, or only one of them. Devices that report no space hold no volume.
// Parameter:   const char *only                        device name with leading slash, NULL for all
// Return:      int                                     volumes printed, -1 on error (reported)
//-------------------------------------------------------------------------------------------------
static int list_volumes(const char *only)
{
    struct q9a_device_info info;
    struct q9_volume_space space;
    char device[sizeof info.name + 2];
    int cursor = 0;
    int shown = 0;

    while ((cursor = q9_device_next((u_int32)cursor, &info)) > 0) {
        if (info.selector || strcmp(info.manager, "scf") == 0 || (!only && !info.active)) continue;
        sprintf(device, "/%s", info.name[0] == '/' ? info.name + 1 : info.name);
        if (only && strcmp(device, only) != 0) continue;
        if (read_space(device, &space) != 0) continue;
        print_volume(device, info.manager[0] ? info.manager : "-", &space);
        ++shown;
    }
    if (cursor < 0) { Q9_REPORT(-cursor, "df: device query failed - "); return -1; }
    return shown;
}

//-------------------------------------------------------------------------------------------------
// Function:    list_file
// Description: Print the volume that holds a file.
// Parameter:   const char *name                        file or directory
// Return:      int                                     0 on success, 1 on error (reported)
//-------------------------------------------------------------------------------------------------
static int list_file(const char *name)
{
    struct q9_volume_space space;
    struct q9_directory_paths here;
    char device[U_NAME_MAX + 2];
    const char *place = name;
    int size = 1;
    int shown;
    error_code error = read_space(name, &space);

    if (error) { u_fail("df", "cannot access", name, (int)error); return 1; }
    if (*name != '/' && q9_get_directories(&here) == 0) place = here.data;
    device[0] = '/';
    if (*place == '/') ++place;
    while (*place && *place != '/' && size < (int)sizeof device - 1) device[size++] = *place++;
    device[size] = 0;
    shown = list_volumes(device);
    if (shown == 0) print_volume(device, "-", &space);      // reached through an alias
    return shown < 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and print the volumes.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error, 2 on wrong usage
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *text;
    int status = 0;
    int names = 0;
    int arg;

    memset(&options, 0, sizeof options);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] != '-' || text[1] == 0) { ++names; continue; }
        while (*++text) {
            if (*text == '?') { usage(); return 0; }
            if (*text == 'h') options.human = 1;
            else if (*text == 'k') options.human = 0;
            else if (*text == 'P') options.posix = 1;
            else if (*text == 'T') options.types = 1;
            else return u_bad_option("df", *text);
        }
    }
    printf("%-14s", "Filesystem");
    if (options.types) printf(" %-6s", "Type");
    if (options.human) printf(" %6s %6s %6s", "Size", "Used", "Avail");
    else printf(" %10s %10s %10s", options.posix ? "1024-blocks" : "1K-blocks", "Used", "Available");
    printf(" %s Mounted on" U_NL, options.posix ? "Capacity" : "Use%");
    if (!names) return list_volumes(NULL) < 0;
    for (arg = 1; arg < argc; ++arg)
        if (argv[arg][0] != '-' || argv[arg][1] == 0) status |= list_file(argv[arg]);
    return status;
}
