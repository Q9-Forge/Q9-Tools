//-------------------------------------------------------------------------------------------------
// File:        dcheck.c
//
// Description: Check the basic RBF volume parameters in sector 0 of devices (read only,
//              no repair).
// Owner:       afoe / cla
// Version:     0.13
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-05| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Reword diagnostic message                                                | gud
// 26-12-30| 0.13| Build on the 64-bit systems                                              | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include "../../include/q9_error.h"
#include <string.h>
#include <modes.h>
#ifdef __Q9_NATIVE64__
#include <types.h>
typedef unsigned char u_char;
typedef struct {
    u_char dd_tot[3];                   // sectors of the volume, big endian
    u_char other[28];
    char dd_name[32];                   // volume name
} *Sector0;
#else
#include <rbf.h>
#endif

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Syntax: dcheck [<opts>] {<device>}\015", stdout);
    fputs("Function: check basic RBF volume information\015", stdout);
    fputs("     -q        quiet mode\015", stdout);
    fputs("     -?        display this help\015", stdout);
    fputs("Note: this Q9 basis is read-only; repair is not enabled.\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    be24
// Description: Read a 24-bit big-endian value, as used for sector numbers in sector 0.
// Parameter:   const u_char *p                         first of three bytes
// Return:      u_int32                                 value
//-------------------------------------------------------------------------------------------------
static u_int32 be24(const u_char *p)
{
    return ((u_int32)p[0] << 16) | ((u_int32)p[1] << 8) | p[2];
}

//-------------------------------------------------------------------------------------------------
// Function:    check_one
// Description: Read sector 0 of a device, print the volume name and parameters and check
//              that total sectors, cluster size and bitmap size are not 0.
// Parameter:   const char *name                        device name, e.g. /h0@
//              int quiet                               1: no output except errors
// Return:      int                                     0 if the volume looks valid, 1 otherwise
//-------------------------------------------------------------------------------------------------
static int check_one(const char *name, int quiet)
{
    path_id path;
    u_char sector[256];
    u_int32 count = 256;
    Sector0 s;
    error_code err;
    int i, c;
    unsigned int cluster, map_bytes;

#ifdef __Q9_NATIVE64__
    char device[34];

    /* A bare device name means the volume, not its root directory. */
    if (*name == '/' && strlen(name) < sizeof device - 1) {
        for (i = 1; name[i] && name[i] != '/' && name[i] != '@'; ++i) { }
        if (!name[i]) {
            strcpy(device, name);
            strcat(device, "@");
            name = device;
        }
    }
#endif
    err = _os_open(name, FAM_READ, &path);
    if (err) { Q9_REPORTF(err, "can't open \"%s\" - ", name); return 1; }
    err = _os_read(path, sector, &count);
    _os_close(path);
    if (err || count < 64) { fprintf(stderr, "can't read sector 0 of \"%s\"\015", name); return 1; }
    s = (Sector0)sector;
    /* Sector 0 bytes 4-5: DD_MAP (bitmap size in bytes),
       bytes 6-7: DD_BIT (sectors per cluster), both big endian. */
    map_bytes = ((unsigned int)sector[4] << 8) | sector[5];
    cluster = ((unsigned int)sector[6] << 8) | sector[7];
    if (!quiet) {
        fputs(name, stdout);
        fputs(": ", stdout);
        /* The last character of the volume name has bit 7 set. */
        for (i = 0; i < 32 && s->dd_name[i]; ++i) {
            c = (unsigned char)s->dd_name[i]; putchar(c & 127);
            if (c & 128) break;
        }
        printf(" sectors=%lu cluster=%u bitmap-bytes=%u\015",
               (unsigned long)be24(s->dd_tot), cluster,
               map_bytes);
    }
    if (be24(s->dd_tot) == 0 || cluster == 0 || map_bytes == 0) {
        fprintf(stderr, "invalid RBF volume parameters in \"%s\"\015", name);
        return 1;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and check the given devices.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 if all volumes look valid, 1 otherwise
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    int quiet = 0, names = 0, status = 0;
    while (--argc > 0) {
        ++argv;
        if (!strcmp(*argv, "-?")) { usage(); return 0; }
        if (!strcmp(*argv, "-q")) { quiet = 1; continue; }
        if (**argv == '-') { fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1; }
        ++names;
        if (check_one(*argv, quiet)) status = 1;
    }
    if (!names) { fputs("no devices specified\015", stderr); return 1; }
    return status;
}
