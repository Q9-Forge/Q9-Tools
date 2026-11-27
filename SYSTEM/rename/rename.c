//-------------------------------------------------------------------------------------------------
// File:        rename.c
//
// Description: Rename a file or directory.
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
#include <string.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    rename [<opts>] <path> <name> [<opts>]\015", stdout);
    fputs("Purpose:  change the name of a file or directory\015", stdout);
    fputs("     -x        resolve path in the execution directory\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Rename the old path to the new name; -x is accepted but has no effect.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *old_name;
    const char *new_name;
    int names;

    old_name = NULL;
    new_name = NULL;
    names = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) { usage(); return 0; }
        if (strcmp(*argv, "-x") == 0) continue;
        if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
            return 1;
        }
        ++names;
        if (old_name == NULL) old_name = *argv;
        else if (new_name == NULL) new_name = *argv;
        else { fputs("too many file names given\015", stderr); return 1; }
    }
    if (names != 2) {
        fputs("you must specify old and new names\015", stderr);
        return 1;
    }
    if (rename(old_name, new_name) != 0) {
        fputs("unable to rename file\015", stderr);
        return 1;
    }
    return 0;
}
