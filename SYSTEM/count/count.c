//-------------------------------------------------------------------------------------------------
// File:        count.c
//
// Description: Count the lines, words or characters of files.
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

// Command line options: one of lines/words/chars is set, breakdown (-b) prints all three,
// divisor (-d) divides the line count (rounded up).
struct options { int lines; int words; int chars; int breakdown; long divisor; };

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    count [<opt>] {<path> [<opts>]}\015", stdout);
    fputs("Purpose:  count lines, words or bytes in files\015", stdout);
    fputs("          no paths: read standard input\015", stdout);
    fputs("     -l        report line count (default)\015", stdout);
    fputs("     -w        report word count\015", stdout);
    fputs("     -c        report character count\015", stdout);
    fputs("     -b        report lines, words and characters together\015", stdout);
    fputs("     -d[=]<n>  divide line count into blocks of <n> lines\015", stdout);
    fputs("     -z=<path> read file names from <path>\015", stdout);
    fputs("     -z        read file names from standard input\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    count_one
// Description: Count lines, words and characters of one file and print the value selected
//              by the options.
// Parameter:   const char *path                        name of the file
//              const struct options *options           command line options
// Return:      int                                     0 on success, 1 if it cannot be opened
//-------------------------------------------------------------------------------------------------
static int count_one(const char *path, const struct options *options)
{
    FILE *input;
    long lines, words, chars;
    int value, in_word;
#if defined(__Q9_NATIVE64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
    int previous_cr = 0;
#endif

    input = path ? fopen(path, "r") : stdin;
    if (path == NULL) path = "stdin";
    if (input == NULL) { fprintf(stderr, "unable to open '%s'\015", path); return 1; }
    lines = 0; words = 0; chars = 0;
    in_word = 0;
    while ((value = fgetc(input)) != EOF) {
        ++chars;
        /* Q9 lines end with CR (\015); LF is counted as well for foreign files. */
#if defined(__Q9_NATIVE64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
        if (value == '\015' || (value == '\012' && !previous_cr)) ++lines;
        previous_cr = value == '\015';
#else
        if (value == '\015' || value == '\012') ++lines;
#endif
        if (value == ' ' || value == '\t' || value == '\015' || value == '\012') in_word = 0;
        else if (!in_word) { ++words; in_word = 1; }
    }
    if (input != stdin) fclose(input);
    if (options->breakdown)
        printf("\"%s\": %ld lines, %ld words, %ld characters\015", path, lines, words, chars);
    else if (options->words)
        printf("\"%s\": %ld words\015", path, words);
    else if (options->chars)
        printf("\"%s\": %ld characters\015", path, chars);
    else {
        long result = options->divisor > 1 ? (lines + options->divisor - 1) / options->divisor : lines;
        if (options->divisor > 1) printf("\"%s\": %ld line blocks\015", path, result);
        else printf("\"%s\": %ld lines\015", path, result);
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    count_list
// Description: Count every file named in a list, one name per line.
// Parameter:   FILE *input                             open list of file names
//              const struct options *options           command line options
// Return:      int                                     0 on success, 1 if one file failed
//-------------------------------------------------------------------------------------------------
static int count_list(FILE *input, const struct options *options)
{
    char line[256];
    int status;
    status = 0;
    while (fgets(line, sizeof line, input) != NULL) {
        char *end = line + strlen(line);
        while (end > line && (end[-1] == '\015' || end[-1] == '\012')) --end;
        *end = 0;
        if (*line != 0 && count_one(line, options) != 0) status = 1;
    }
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and count the given files.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct options options;
    FILE *list;
    int status, names;
    options.lines = 1; options.words = 0; options.chars = 0; options.breakdown = 0; options.divisor = 1;
    list = NULL; status = 0; names = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) { usage(); return 0; }
        else if (strcmp(*argv, "-l") == 0) { options.lines = 1; options.words = 0; options.chars = 0; }
        else if (strcmp(*argv, "-w") == 0) { options.words = 1; options.lines = 0; options.chars = 0; }
        else if (strcmp(*argv, "-c") == 0) { options.chars = 1; options.lines = 0; options.words = 0; }
        else if (strcmp(*argv, "-b") == 0) {
            options.lines = 1; options.words = 1; options.chars = 1; options.breakdown = 1;
        }
        else if (strcmp(*argv, "-z") == 0) list = stdin;
        else if (strncmp(*argv, "-z=", 3) == 0) list = fopen(*argv + 3, "r");
        else if (strncmp(*argv, "-d", 2) == 0) {
            const char *value = *argv + 2;
            if (*value == '=') ++value;
            options.divisor = atol(value);
            if (options.divisor < 1) { fputs("invalid divisor value\015", stderr); return 1; }
        } else if (**argv == '-') { fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1; }
        else { ++names; if (count_one(*argv, &options) != 0) status = 1; }
    }
    if (list != NULL) status |= count_list(list, &options);
    if (list == NULL && names == 0) return count_one(NULL, &options);
    if (list != NULL && list != stdin) fclose(list);
    return status;
}
