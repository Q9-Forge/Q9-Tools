//-------------------------------------------------------------------------------------------------
// File:        what.c
//
// Description: Search files for the marker @(#) and print the identification text after it.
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
    fputs("Usage:    what [<opts>] <file> {[<file>] [<opts>]}\015", stdout);
    fputs("Purpose:  extract @(#) identification strings from files\015", stdout);
    fputs("     -s   stop after the first match in each file\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    search_file
// Description: Print the text after each @(#) marker of a file; the text ends at '"', '>',
//              a NUL byte or after 255 characters.
// Parameter:   const char *path                        name of the file
//              int first_only                          1: stop after the first match
// Return:      int                                     0 (also if nothing found), 1 on error
//-------------------------------------------------------------------------------------------------
static int search_file(const char *path, int first_only)
{
    FILE *input;
    int a, b, c, d;
    int found;

    input = fopen(path, "rb");
    if (input == NULL) { fprintf(stderr, "unable to open '%s'\015", path); return 1; }
    found = 0;
    a = 0; b = 0; c = 0; d = 0;
    while ((d = fgetc(input)) != EOF) {
        a = b; b = c; c = d;
        if (a != '@' || b != '(' || c != '#') continue;
        {
            char text[256];
            int length = 0;
            while ((d = fgetc(input)) != EOF && d != '"' && d != '>' && d != 0 && length < 255)
                text[length++] = (char)d;
            text[length] = 0;
            printf("%s: %s\015", path, text);
            found = 1;
            if (first_only) break;
        }
    }
    fclose(input);
    return found ? 0 : 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and search the given files.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    int first_only;
    int status;
    int names;

    first_only = 0;
    status = 0;
    names = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) { usage(); return 0; }
        else if (strcmp(*argv, "-s") == 0) first_only = 1;
        else if (**argv == '-') { fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1; }
        else { ++names; if (search_file(*argv, first_only) != 0) status = 1; }
    }
    if (names == 0) { fputs("you must specify file names\015", stderr); return 1; }
    return status;
}
