//-------------------------------------------------------------------------------------------------
// File:        tee.c
//
// Description: Copy standard input to standard output and to up to 16 files.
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
    fputs("Usage:    tee {<path>}\015", stdout);
    fputs("Purpose:  duplicate standard input to standard output and output files\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Open all output files and copy standard input to each of them.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    FILE *outputs[16];
    char buffer[512];
    int count;
    int index;
    int bytes;
    int status;

    count = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) { usage(); return 0; }
        if (**argv == '-') { fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1; }
        if (count >= 16) { fputs("too many output paths\015", stderr); return 1; }
        outputs[count] = fopen(*argv, "w");
        if (outputs[count] == NULL) { fprintf(stderr, "unable to open '%s'\015", *argv); return 1; }
        ++count;
    }
    if (count == 0) { fputs("you must specify output paths\015", stderr); return 1; }
    status = 0;
    while ((bytes = fread(buffer, 1, sizeof buffer, stdin)) > 0) {
        if (fwrite(buffer, 1, bytes, stdout) != (size_t)bytes) status = 1;
        for (index = 0; index < count; ++index)
            if (fwrite(buffer, 1, bytes, outputs[index]) != (size_t)bytes) status = 1;
    }
    for (index = 0; index < count; ++index) fclose(outputs[index]);
    return status;
}
