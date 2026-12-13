//-------------------------------------------------------------------------------------------------
// File:        paths.c
//
// Description: Open paths and display path number, device name, file position and size.
// Owner:       afoe / cla
// Version:     0.12
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-05| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Reword usage and diagnostic messages                                     | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <modes.h>
#include <sg_codes.h>
#ifdef __Q9_NATIVE64__
#include "abi.h"

static int list_paths(int hex)
{
    struct q9a_path_info p;
    int cursor = 0;
    fputs("System  Device      Mode  Refs\015", stdout);
    while ((cursor = q9_path_report(cursor, &p, Q9A_PATH_NEXT, 0)) > 0) {
        const char *mode = p.mode == 3 ? "rw" : p.mode == 2 ? "-w" : p.mode == 1 ? "r-" : "--";
        printf(hex ? "  %04x  %-10s  %-4s  %04x\015" : "%6u  %-10s  %-4s  %4u\015",
               p.system, p.device, mode, p.references);
    }
    if (cursor < 0) fprintf(stderr, "paths: query failed, error %d\015", -cursor);
    return cursor < 0;
}
#endif

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   paths [<opts>] {<path>}\015", stdout);
#ifdef __Q9_NATIVE64__
    fputs("         With no names, list open system paths. Use pd <number> for details.\015", stdout);
#endif
    fputs("Purpose: show path number, device, file offset and size\015", stdout);
    fputs("     -h        format numeric values in hexadecimal\015", stdout);
    fputs("     -?        show this help message\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    inspect
// Description: Open a path for reading and print its path number, device name, position
//              and size (GetStat calls; values stay 0 if a call fails).
// Parameter:   const char *name                        name of the path
//              int hex                                 1: print numbers in hexadecimal
// Return:      int                                     0 on success, 1 if it cannot be opened
//-------------------------------------------------------------------------------------------------
static int inspect(const char *name, int hex)
{
    path_id path;
    char dev[64];
    u_int32 pos = 0, size = 0;
    error_code e;

    e = _os_open(name, FAM_READ, &path);
    if (e) {
        fprintf(stderr, "can't open '%s' - Error #%03d\015", name, e);
        return 1;
    }
    dev[0] = 0;
#ifdef __Q9_NATIVE64__
    struct q9a_path_info info;
    int result = q9_path_report(path, &info, Q9A_PATH_LOCAL, 0);
    if (result <= 0) {
        _os_close(path);
        fprintf(stderr, "paths: can't inspect '%s'\015", name);
        return 1;
    }
    memcpy(dev, info.device, sizeof(info.device));
    /* A newly opened read path is at offset zero. */
#else
    _os_gs_devnm(path, dev);
    _os_gs_pos(path, &pos);
#endif
    _os_gs_size(path, &size);
    if (hex)
        printf("%s: path=%04lx device=%s pos=%08lx size=%08lx\015",
               name, (unsigned long)path, dev,
               (unsigned long)pos, (unsigned long)size);
    else
        printf("%s: path=%lu device=%s pos=%lu size=%lu\015",
               name, (unsigned long)path, dev,
               (unsigned long)pos, (unsigned long)size);
    _os_close(path);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and inspect the given paths.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    int hex = 0, status = 0, names = 0;
    while (--argc > 0) {
        ++argv;
        if (!strcmp(*argv, "-?")) { usage(); return 0; }
        if (!strcmp(*argv, "-h")) { hex = 1; continue; }
        if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
            return 1;
        }
        ++names;
        if (inspect(*argv, hex)) status = 1;
    }
#ifdef __Q9_NATIVE64__
    if (!names) return list_paths(hex);
#else
    if (!names) { fputs("no paths specified\015", stderr); return 1; }
#endif
    return status;
}
