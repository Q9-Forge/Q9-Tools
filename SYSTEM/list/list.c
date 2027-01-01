//-------------------------------------------------------------------------------------------------
// File:        list.c
//
// Description: Copy the contents of files to standard output.
// Owner:       afoe / cla
// Version:     0.15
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
// 26-11-30| 0.13| Document the current handling of -x                                     | codex
// 26-12-12| 0.14| Use ReadLn and WritLn for ARM64 file listings                            | codex
// 26-12-30| 0.15| Lines that end with LF start at the left margin on a terminal            | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include "../../include/q9_line_ends.h"

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    list [<opts>] {<path> [<opts>]}\015", stdout);
    fputs("Purpose:  write file contents to standard output\015", stdout);
    fputs("     -z=<path> read file names from <path>\015", stdout);
    fputs("     -z        read file names from standard input\015", stdout);
    fputs("     -x        accepted for compatibility; paths are opened as given\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    list_one
// Description: Copy one file to standard output.
// Parameter:   const char *path                        name of the file
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int list_one(const char *path)
{
#ifdef __Q9_NATIVE64__
    path_id input;
    char buffer[512];
    int status = 0;
    int terminal = q9_stdout_is_terminal();
    int after_cr = 0;

    if (_os_open(path, FAM_READ, &input)) {
        fprintf(stderr, "unable to open '%s'\015", path);
        return 1;
    }
    for (;;) {
        u_int32 count = sizeof buffer;
        error_code error = _os_readln(input, buffer, &count);
        if (error == 211 || (!error && !count)) break;
        if (error) {
            status = 1;
            break;
        }
        if (terminal) count = (u_int32)q9_terminal_lines(buffer, count, &after_cr);
        /* SCF supplies the line feed according to PD.ALF. A long record
           can span several reads without an extra terminator. */
        u_int32 sent = 0;
        while (sent < count) {
            u_int32 n = count - sent;
            if (_os_writln(1, buffer + sent, &n) || !n) {
                status = 1;
                break;
            }
            sent += n;
        }
        if (status) break;
    }
    if (_os_close(input)) status = 1;
    return status;
#else
    FILE *input;
    char buffer[512];
    size_t count;
    int terminal = q9_stdout_is_terminal();
    int after_cr = 0;

    input = fopen(path, "r");
    if (input == NULL) {
        fprintf(stderr, "unable to open '%s'\015", path);
        return 1;
    }
    while ((count = fread(buffer, 1, sizeof buffer, input)) > 0) {
        if (terminal) count = q9_terminal_lines(buffer, count, &after_cr);
        if (count > 0 && fwrite(buffer, 1, count, stdout) != (size_t)count) {
            fclose(input);
            return 1;
        }
    }
    fclose(input);
    return 0;
#endif
}

//-------------------------------------------------------------------------------------------------
// Function:    list_names
// Description: List every file named in a list, one name per line.
// Parameter:   FILE *input                             open list of file names
// Return:      int                                     0 on success, 1 if one file failed
//-------------------------------------------------------------------------------------------------
static int list_names(FILE *input)
{
    char line[256];
    int status;

    status = 0;
    while (fgets(line, sizeof line, input) != NULL) {
        char *end;
        end = line + strlen(line);
        while (end > line && (end[-1] == '\015' || end[-1] == '\012')) --end;
        *end = 0;
        if (*line != 0 && list_one(line) != 0) status = 1;
    }
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and list the given files.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    FILE *list;
    int status;
    int names;

    list = NULL;
    status = 0;
    names = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) { usage(); return 0; }
        else if (strcmp(*argv, "-z") == 0) list = stdin;
        else if (strncmp(*argv, "-z=", 3) == 0) {
            list = fopen(*argv + 3, "r");
            if (list == NULL) { fprintf(stderr, "unable to open '%s'\015", *argv + 3); return 1; }
        } else if (strcmp(*argv, "-x") == 0) {
            /* -x is accepted for compatibility but not evaluated: names are opened as given. */
        } else if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1;
        } else {
            ++names;
            if (list_one(*argv) != 0) status = 1;
        }
    }
    if (list != NULL) status |= list_names(list);
    if (list == NULL && names == 0) { fputs("missing file names or -z list\015", stderr); status = 1; }
    if (list != NULL && list != stdin) fclose(list);
    return status;
}
