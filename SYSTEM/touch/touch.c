//-------------------------------------------------------------------------------------------------
// File:        touch.c
//
// Description: Set the modification date of files to the current time; missing files are
//              created.
// Owner:       afoe / cla
// Version:     0.12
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
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <rbf.h>
#include <modes.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   touch [<opts>] {<path> [<opts>]}\015", stdout);
    fputs("Purpose: set file modification timestamps to the current time\015", stdout);
    fputs("     -c        do not create missing files\015", stdout);
    fputs("     -q        continue processing after errors\015", stdout);
    fputs("     -?        show this help message\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    touch_one
// Description: Open (or create) a file and set the date in its RBF file descriptor to the
//              current time.
// Parameter:   const char *name                        name of the file
//              int no_create                           1: do not create a missing file
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int touch_one(const char *name, int no_create)
{
    path_id path;
    fd_stats fd;
    time_t now;
    struct tm *tmv;
    error_code err;

    err = _os_open(name, FAM_READ | FAM_WRITE, &path);
    /* 216 = E_PNNF (path name not found): create the file with owner read/write
       attributes (3). */
    if (err == 216 && !no_create) {
#ifdef __Q9_X86__
        /* E_PNNF only; do not truncate a file created concurrently. */
        err = _os_create(name, FAM_READ | FAM_WRITE | FAM_NOCREATE, &path, 3);
#else
        err = _os_create(name, FAM_READ | FAM_WRITE, &path, 3);
#endif
    }
    if (err != 0) {
        fprintf(stderr, "unable to open \"%s\"\015", name);
        return 1;
    }
    err = _os_gs_fd(path, sizeof fd, &fd);
    if (err == 0) {
        now = time((time_t *)0);
        /* Q9/x86 keeps the modification time as time_t in fd_mtime; Q9/68k keeps
           it as five bytes YY MM DD hh mm in fd_date. */
#ifdef __Q9_X86__
        if (now == (time_t)-1) err=1;
        else { fd.fd_mtime=now;err=_os_ss_fd(path,&fd); }
#else
        tmv = localtime(&now);
        if (tmv == (struct tm *)0)
            err = 1;
        else {
            /* Q9 stores the year as years since 1900. */
            fd.fd_date[0] = (u_char)tmv->tm_year;
            fd.fd_date[1] = (u_char)(tmv->tm_mon + 1);
            fd.fd_date[2] = (u_char)tmv->tm_mday;
            fd.fd_date[3] = (u_char)tmv->tm_hour;
            fd.fd_date[4] = (u_char)tmv->tm_min;
            err = _os_ss_fd(path, &fd);
        }
#endif
    }
    _os_close(path);
    if (err != 0) {
        fprintf(stderr, "can't set file date for \"%s\"\015", name);
        return 1;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and touch the given files; without -q the first
//              error stops processing.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    int no_create = 0, quiet = 0, status = 0, names = 0;
    while (--argc > 0) {
        ++argv;
        if (!strcmp(*argv, "-?")) { usage(); return 0; }
        if (!strcmp(*argv, "-c")) { no_create = 1; continue; }
        if (!strcmp(*argv, "-q")) { quiet = 1; continue; }
        if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
            return 1;
        }
        ++names;
        if (touch_one(*argv, no_create) != 0) {
            status = 1;
            if (!quiet) break;
        }
    }
    if (names == 0) { fputs("missing target file names\015", stderr); return 1; }
    return status;
}
