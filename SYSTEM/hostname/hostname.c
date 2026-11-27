//-------------------------------------------------------------------------------------------------
// File:        hostname.c
//
// Description: Display or set the Internet host name of this system.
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
extern int gethostname(char *, int);
extern int sethostname(char *, int);

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Without argument print the host name, with one argument set it.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    char name[128];
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "-?") == 0)) {
        if (argc == 2 && strcmp(argv[1], "-?") == 0) {
            fputs("Usage:   hostname [<name>]\015Purpose: show or set the network host name\015", stdout);
            return 0;
        }
        fputs("extra arguments not allowed\015", stderr); return 1;
    }
    if (argc == 2) {
        if (sethostname(argv[1], strlen(argv[1])) != 0) { fputs("unable to set host name\015", stderr); return 1; }
        return 0;
    }
    if (gethostname(name, sizeof name) != 0) { fputs("unable to read host name\015", stderr); return 1; }
    printf("%s\015", name);
    return 0;
}
