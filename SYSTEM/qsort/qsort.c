//-------------------------------------------------------------------------------------------------
// File:        qsort.c
//
// Description: Sort the lines of text files in memory, optionally on one field.
// Owner:       afoe / cla
// Version:     0.13
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-10| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Reword usage and diagnostic messages                                     | gud
// 26-12-12| 0.13| Globals through q9_globals.h (Q9G) on every target                       | afoe
//---------+-----+--------------------------------------------------------------------------+------

#include "../../include/q9_tool_abi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../include/q9_globals.h"

struct q9_globals {
    int field_number;                   /* -f=: field to sort on, 0 = whole line */
    int separator;                      /* -c=: field separator character */
};
Q9_GLOBALS_DEFINE;

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the command syntax and options.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Syntax: qsort [<opts>] {<file> [<opts>]}\015", stdout);
    fputs("Function: sort strings in memory\015", stdout);
    fputs("     -f=<num>  sort on field <num>\015", stdout);
    fputs("     -c=<char> field separation character\015", stdout);
    fputs("     -z[=]path read file names from path/stdin\015", stdout);
    fputs("     -?        display this help\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    key
// Description: Return the sort key of a line: the whole line or the selected field
//              (fields count from 1, split at the separator character).
// Parameter:   const char *line                        input line
//              char *out                               buffer for the extracted field
//              size_t size                             size of out in bytes
// Return:      const char *                            line itself, or out with the field
//-------------------------------------------------------------------------------------------------
static const char *key(const char *line, char *out, size_t size)
{
    const char *p = line;
    int field = 1;
    size_t n = 0;
    if (Q9G.field_number <= 0) return line;
    while (*p && field < Q9G.field_number) {
        if (*p == Q9G.separator) ++field;
        ++p;
    }
    while (*p && *p != Q9G.separator && *p != '\015' && *p != '\012' && n + 1 < size)
        out[n++] = *p++;
    out[n] = 0;
    return out;
}

//-------------------------------------------------------------------------------------------------
// Function:    compare_lines
// Description: Compare two line pointers by sort key, for qsort().
// Parameter:   const void *left                        pointer to the first line pointer
//              const void *right                       pointer to the second line pointer
// Return:      int                                     <0, 0 or >0 as strcmp()
//-------------------------------------------------------------------------------------------------
static int compare_lines(const void *left, const void *right)
{
    char a[256], b[256];
    return strcmp(key(*(const char **)left, a, sizeof a),
                  key(*(const char **)right, b, sizeof b));
}

//-------------------------------------------------------------------------------------------------
// Function:    read_file
// Description: Read all lines of a file into newly allocated strings.
// Parameter:   FILE *input                             open input file
//              char **lines                            line table
//              int *count                              number of lines in the table, updated
//              int limit                               capacity of the table
// Return:      int                                     0 on success, 1 on error or full table
//-------------------------------------------------------------------------------------------------
static int read_file(FILE *input, char **lines, int *count, int limit)
{
    char buffer[512];
    char *copy;
    size_t length;
    while (fgets(buffer, sizeof buffer, input) != NULL) {
        if (*count >= limit) return 1;
        length = strlen(buffer);
        copy = (char *)malloc(length + 1);
        if (!copy) return 1;
        strcpy(copy, buffer);
        lines[(*count)++] = copy;
    }
    return ferror(input) ? 1 : 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    read_named_list
// Description: Read the lines of every file named in a list.
// Parameter:   FILE *list                              open list, one file name per line
//              char **lines                            line table
//              int *count                              number of lines in the table, updated
//              int limit                               capacity of the table
// Return:      int                                     0 on success, 1 if a file failed
//-------------------------------------------------------------------------------------------------
static int read_named_list(FILE *list, char **lines, int *count, int limit)
{
    char name[256];
    FILE *input;
    int status = 0;
    while (fgets(name, sizeof name, list) != NULL) {
        char *end = name + strlen(name);
        while (end > name && (end[-1] == '\015' || end[-1] == '\012')) --end;
        *end = 0;
        if (!*name) continue;
        input = fopen(name, "r");
        if (!input) { fprintf(stderr, "unable to open '%s'\015", name); status = 1; continue; }
        if (read_file(input, lines, count, limit)) status = 1;
        fclose(input);
    }
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options, read all input lines, sort and print them.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    char *lines[2048];
    FILE *list = NULL, *input;
    const char *name;
    int count = 0, status = 0, i;
    Q9G.field_number = 0;
    Q9G.separator = ' ';
    while (--argc > 0) {
        ++argv;
        if (!strcmp(*argv, "-?")) { usage(); return 0; }
        if (!strncmp(*argv, "-f=", 3)) { Q9G.field_number = atoi(*argv + 3); if (Q9G.field_number < 1) return 1; continue; }
        if (!strncmp(*argv, "-c=", 3)) { name = *argv; Q9G.separator = (unsigned char)name[3]; if (!Q9G.separator) return 1; continue; }
        if (!strcmp(*argv, "-z")) { list = stdin; continue; }
        if (!strncmp(*argv, "-z=", 3)) { list = fopen(*argv + 3, "r"); if (!list) return 1; continue; }
        if (**argv == '-') { fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1; }
        name = *argv;
        input = fopen(name, "r");
        if (!input) { fprintf(stderr, "unable to open '%s'\015", name); status = 1; continue; }
        if (read_file(input, lines, &count, 2048)) status = 1;
        fclose(input);
    }
    if (list) {
        if (read_named_list(list, lines, &count, 2048)) status = 1;
        if (list != stdin) fclose(list);
    }
    if (!list && count == 0 && status == 0) read_file(stdin, lines, &count, 2048);
    qsort(lines, (size_t)count, sizeof(char *), compare_lines);
    for (i = 0; i < count; ++i) { fputs(lines[i], stdout); free(lines[i]); }
    return status;
}
