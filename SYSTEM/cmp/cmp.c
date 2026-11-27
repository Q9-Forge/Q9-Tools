//-------------------------------------------------------------------------------------------------
// File:        cmp.c
//
// Description: Compare two files byte by byte and report the number of differing bytes.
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

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    cmp [<opts>] <path1> <path2> [<opts>]\015", stdout);
    fputs("Purpose:  compare two files byte by byte\015", stdout);
    fputs("     -t          show only compared and differing byte counts\015", stdout);
    fputs("     -s          quiet mode, exit on first difference\015", stdout);
    fputs("     -b[=]<size> I/O buffer size in KB\015", stdout);
    fputs("     -x          (not implemented)\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options, compare both files in blocks of the -b buffer size
//              (in KB, 1..64) and print the result; -s stops at the first mismatch.
// Parameter:   int argc                                count of command line parameters
//              char **argv                             command line parameters
// Return:      int                                     0 if the files are equal, else 1
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *first;
    const char *second;
    FILE *one;
    FILE *two;
    unsigned long compared;
    unsigned long different;
    int totals;
    int silent;
    unsigned char *buffer_one;
    unsigned char *buffer_two;
    size_t buffer_size;
    size_t count_one;
    size_t count_two;
    size_t index;

    first = second = NULL;
    totals = 0;
    silent = 0;
    buffer_size = 4096;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) { usage(); return 0; }
        else if (strcmp(*argv, "-t") == 0) totals = 1;
        else if (strcmp(*argv, "-s") == 0) silent = 1;
        else if (!strncmp(*argv, "-b", 2)) {
            const char *value = *argv + 2;
            long kb;
            if (*value == '=') ++value;
            kb = atol(value);
            if (kb < 1 || kb > 64) { fputs("invalid buffer size for -b\015", stderr); return 1; }
            buffer_size = (size_t)kb * 1024;
        }
        else if (**argv == '-') { fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1; }
        else if (first == NULL) first = *argv;
        else if (second == NULL) second = *argv;
        else { fputs("too many file paths given\015", stderr); return 1; }
    }
    if (first == NULL || second == NULL) { fputs("two file paths are required\015", stderr); return 1; }
    one = fopen(first, "rb");
    two = fopen(second, "rb");
    if (one == NULL || two == NULL) {
        if (one != NULL) fclose(one);
        if (two != NULL) fclose(two);
        fputs("can't open input file\015", stderr);
        return 1;
    }
    buffer_one = (unsigned char *)malloc(buffer_size);
    buffer_two = (unsigned char *)malloc(buffer_size);
    if (buffer_one == NULL || buffer_two == NULL) {
        if (buffer_one) free(buffer_one);
        if (buffer_two) free(buffer_two);
        fclose(one); fclose(two);
        fputs("out of memory for compare buffers\015", stderr);
        return 1;
    }
    compared = different = 0;
    for (;;) {
        count_one = fread(buffer_one, 1, buffer_size, one);
        count_two = fread(buffer_two, 1, buffer_size, two);
        if (count_one == 0 && count_two == 0) break;
        for (index = 0; index < count_one || index < count_two; ++index) {
            ++compared;
            if (index >= count_one || index >= count_two || buffer_one[index] != buffer_two[index]) {
                ++different;
                if (silent) break;
            }
        }
        if (silent && different) break;
    }
    free(buffer_one);
    free(buffer_two);
    fclose(one);
    fclose(two);
    if (silent) {
        /* -s prints nothing; only the exit status reports the result. */
    } else if (totals) {
        printf("Differing bytes: %08lx\015", different);
        printf("Compared bytes:  %08lx\015", compared);
    } else if (different == 0) {
        fputs("files match\015", stdout);
    } else {
        fputs("files differ\015", stdout);
        printf("Differing bytes: %08lx\015", different);
        printf("Compared bytes:  %08lx\015", compared);
    }
    return different == 0 ? 0 : 1;
}
