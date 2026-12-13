//-------------------------------------------------------------------------------------------------
// File:        link.c
//
// Description: Link modules that are already in memory, which increments their link count.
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
#if !defined(__Q9_NATIVE64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
#include <errno.h>
#endif
#include <module.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   link [<opts>] {<modname> [<opts>]}\015", stdout);
    fputs("Purpose: increment the link count of resident modules\015", stdout);
    fputs("     -z=<path> read module names from <path>\015", stdout);
    fputs("     -z        read module names from standard input\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    link_one
// Description: Link one module by name with _os_link.
// Parameter:   const char *text                        module name
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int link_one(const char *text)
{
#if !defined(__Q9_NATIVE64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
    char *name;
    mh_com *header;
    void *data;
    u_int16 type_lang;
    u_int16 attr_rev;
#endif
    error_code error;

    /* _os_link moves the name pointer past the name, so it gets a copy of the pointer.
       Type/language 0 accepts a module of any type. */
#if defined(__Q9_NATIVE64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
    error = q9_link_resident(text);
#else
    name = (char *)text;
    type_lang = 0;
    attr_rev = 0;
    error = _os_link(&name, &header, &data, &type_lang, &attr_rev);
#endif
    if (error != 0) {
        fprintf(stderr, "can't link \"%s\".  Error #" Q9_ERROR_FORMAT "\015", text, Q9_ERROR_ARGS(error));
        return 1;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and link the given modules.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    FILE *list;
    char line[256];
    int status;
    int module_count;

    list = NULL;
    status = 0;
    module_count = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) {
            usage();
            return 0;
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
        } else if (link_one(*argv) != 0) {
            status = 1;
            ++module_count;
        } else {
            ++module_count;
        }
    }
    if (list == NULL) {
        if (status == 0 && module_count == 0)
            fputs("missing module names or -z list\015", stderr);
        return module_count == 0 ? 1 : status;
    }
    while (fgets(line, sizeof line, list) != NULL) {
        char *end;
        end = line + strlen(line);
        while (end > line && (end[-1] == '\015' || end[-1] == '\012'))
            --end;
        *end = 0;
        if (*line != 0 && link_one(line) != 0)
            status = 1;
    }
    if (list != stdin)
        fclose(list);
    return status;
}
