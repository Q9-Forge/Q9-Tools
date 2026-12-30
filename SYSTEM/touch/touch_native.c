//-------------------------------------------------------------------------------------------------
// File:        touch_native.c
//
// Description: Set the modification time of files to the current time, on the 64-bit systems.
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

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <modes.h>
#include "../../include/q9_error.h"
#include "q9errno.h"

#define FIRST_YEAR  80      // 1980, in years since 1900: an earlier date means that the clock is not set

extern error_code q9_set_file_time(path_id path, const struct tm *when);

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   touch [<opts>] {<path> [<opts>]}\015"
          "Purpose: set file modification timestamps to the current time\015"
          "     -c        do not create missing files\015"
          "     -q        continue processing after errors\015"
          "     -?        show this help message\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    touch_one
// Description: Set the time of one file or directory, and create a missing file.
// Parameter:   const char *name                        path
//              int create                              create a missing file
// Return:      int                                     0 on success, 1 on error (reported)
//-------------------------------------------------------------------------------------------------
static int touch_one(const char *name, int create)
{
    path_id path;
    time_t now = time(NULL);
    struct tm *when = localtime(&now);
    error_code error = _os_open(name, FAM_READ, &path);
    error_code closed;
    int created = 0;

    if (error) {
        error_code directory = _os_open(name, FAM_READ | FAM_DIR, &path);
        if (!directory) error = 0;
    }
    if (error == Q9_ERR_PNNF) {
        FILE *file;
        if (!create) return 0;
        file = fopen(name, "a");
        created = 1;
        if (file != NULL && fclose(file) == 0) error = _os_open(name, FAM_READ, &path);
    }
    if (error) { Q9_REPORTF(error, "touch: can't open \"%s\" - ", name); return 1; }
    if (when == NULL || when->tm_year < FIRST_YEAR) {
        (void)_os_close(path);
        if (created) return 0;
        fputs("touch: the clock is not set\015", stderr);
        return 1;
    }
    error = q9_set_file_time(path, when);
    closed = _os_close(path);
    if (!error) error = closed;
    if (error) { Q9_REPORTF(error, "touch: can't set the time of \"%s\" - ", name); return 1; }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and touch the files.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    int create = 1;
    int quiet = 0;
    int status = 0;
    int names = 0;

    while (--argc > 0) {
        ++argv;
        if (!strcmp(*argv, "-?")) { usage(); return 0; }
        if (!strcmp(*argv, "-c")) { create = 0; continue; }
        if (!strcmp(*argv, "-q")) { quiet = 1; continue; }
        if (**argv == '-') { fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1; }
        ++names;
        if (touch_one(*argv, create) != 0) {
            status = 1;
            if (!quiet) break;
        }
    }
    if (names == 0) { fputs("missing target file names\015", stderr); return 1; }
    return status;
}
