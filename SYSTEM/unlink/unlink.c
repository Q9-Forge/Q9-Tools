//-------------------------------------------------------------------------------------------------
// File:        unlink.c
//
// Description: Unlink modules from memory.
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
#include "../../include/q9_error.h"
#include <string.h>
#include <module.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    unlink [<opts>] {<modnames> [<opts>]}\015", stdout);
    fputs("Purpose:  decrement link counts and release resident modules\015", stdout);
#if !defined(__Q9_NATIVE64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
    fputs("     -f        force module removal\015", stdout);
#endif
    fputs("     -z=<path> read module names from <path>\015", stdout);
    fputs("     -z        read module names from standard input\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    unlink_one
// Description: Link the module to get its header, then unlink it with _os_unlink.
// Parameter:   const char *text                        module name
//              int force                               1 for -f
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int unlink_one(const char *text, int force)
{
#if defined(__Q9_NATIVE64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
    error_code error;
    if (force) { fputs("forced module removal is not supported on ARM64\015",stderr); return 1; }
    error = q9_unload_resident(text);
#else
    char *name = (char *)text; mh_com *header; void *data; u_int16 type=0, attr=0; error_code error;
    error = _os_link(&name, &header, &data, &type, &attr);
    if (error != 0) { fprintf(stderr,"can't link '%s' - Error #" Q9_ERROR_FORMAT "\015",text,Q9_ERROR_ARGS(error)); return 1; }
    if (force) attr |= 0x8000;
    error = _os_unlink(header);
#endif
    if (error != 0) { fprintf(stderr,"can't unlink '%s' - Error #" Q9_ERROR_FORMAT "\015",text,Q9_ERROR_ARGS(error)); return 1; }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Unlink all named modules; -z reads names from stdin, -z=file from a file.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 if all modules were unlinked, 1 otherwise
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    FILE *list = NULL;
    int force = 0, status = 0, names = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) {
            usage();
            return 0;
        } else if (strcmp(*argv, "-f") == 0) {
            force = 1;
        } else if (strcmp(*argv, "-z") == 0) {
            list = stdin;
        } else if (strncmp(*argv, "-z=", 3) == 0) {
            list = fopen(*argv + 3, "r");
            if (list == NULL) {
                fprintf(stderr, "unable to open \"%s\"\015", *argv + 3);
                return 1;
            }
        } else if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
            return 1;
        } else {
            ++names;
            if (unlink_one(*argv, force) != 0)
                status = 1;
        }
    }
    if (list != NULL) {
        char line[256];
        while (fgets(line, sizeof line, list) != NULL) {
            char *end = line + strlen(line);
            while (end > line && (end[-1] == '\015' || end[-1] == '\012'))
                --end;
            *end = 0;
            if (*line != 0) {
                ++names;
                if (unlink_one(line, force) != 0)
                    status = 1;
            }
        }
        if (list != stdin)
            fclose(list);
    }
    if (names == 0) {
        fputs("missing module names or -z list\015", stderr);
        return 1;
    }
    return status;
}
