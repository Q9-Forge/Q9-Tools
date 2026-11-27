//-------------------------------------------------------------------------------------------------
// File:        printenv.c
//
// Description: Print the environment variables of the current process.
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

/* The Q9 C runtime exports the process environment as _environ. */
extern char **_environ;

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Print each environment string, one per line.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on unknown option
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    char **place;
    if (argc > 1) {
        if (argc == 2 && strcmp(argv[1], "-?") == 0) {
            fputs("Usage:    printenv [<opt>]\015Purpose:  print current environment variables\015Options:  -?  show this help message\015", stdout);
            return 0;
        }
        fputs("unrecognized option\015", stderr); return 1;
    }
    for (place = _environ; place != NULL && *place != NULL; ++place)
        printf("%s\015", *place);
    return 0;
}
