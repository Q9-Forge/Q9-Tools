//-------------------------------------------------------------------------------------------------
// File:        printenv_native.c
//
// Description: Print the environment variables of the shell, on the 64-bit systems.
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
#include <types.h>

extern const char *q9_environment(u_int32 *cursor, u_int32 *length);

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Print all variables, or the value of one.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 if the variable is missing or on wrong usage
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *item;
    u_int32 cursor = 0;
    u_int32 length;
    size_t size;
    int found = argc < 2;

    if (argc > 1 && !strcmp(argv[1], "-?")) {
        fputs("Usage:    printenv [<name>]\015Purpose:  print environment variables\015", stdout);
        return 0;
    }
    if (argc > 2 || (argc == 2 && argv[1][0] == '-')) {
        fputs("unrecognized option\015", stderr);
        return 1;
    }
    size = argc == 2 ? strlen(argv[1]) : 0;
    while ((item = q9_environment(&cursor, &length)) != NULL) {
        if (argc == 2) {
            if (length <= size || item[size] != '=' || memcmp(item, argv[1], size) != 0) continue;
            item += size + 1;
            length -= (u_int32)size + 1;
            found = 1;
        }
        (void)fwrite(item, 1, length, stdout);
        fputs("\015", stdout);
    }
    return !found;
}
