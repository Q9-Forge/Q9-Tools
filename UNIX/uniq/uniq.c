//-------------------------------------------------------------------------------------------------
// File:        uniq.c
//
// Description: Report or omit repeated adjacent lines (UNIX uniq) with counting, selection of
//              repeated or unique lines, case folding and skipping of fields or characters.
// Owner:       afoe / ada
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-08| 0.10| Initial version                                                          | ada
// 26-12-13| 0.11| Q9G globals for x86/ESP32; line buffers on the heap (RV64 data windows) | afoe
//---------+-----+--------------------------------------------------------------------------+------

#include <ctype.h>
#include "../common/unix.h"

#define LINE_MAX_BYTES  4096    // longest line kept (longer lines are compared up to here)

// Command line options.
struct options {
    int count;                  // -c: prefix lines with the number of occurrences
    int repeated;               // -d: only print repeated lines
    int unique;                 // -u: only print lines that are not repeated
    int ignore_case;            // -i: compare without regard to case
    int skip_fields;            // -f N: skip N fields
    int skip_chars;             // -s N: skip N characters
    int check_chars;            // -w N: compare at most N characters (0 = all)
};

#include "../../include/q9_globals.h"

struct q9_globals {
    char *current;                   // line of the current group (LINE_MAX_BYTES, heap)
    char *next_line;                 // line just read (LINE_MAX_BYTES, heap)
};
Q9_GLOBALS_DEFINE;

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    uniq [-c|-d|-u] [-i] [-f N] [-s N] [-w N] [input [output]]" U_NL, stdout);
    fputs("Purpose:  filter adjacent matching lines ('-' or no input: standard input)" U_NL, stdout);
    fputs("     -c     prefix lines by the number of occurrences" U_NL, stdout);
    fputs("     -d     only print duplicate lines, one for each group" U_NL, stdout);
    fputs("     -u     only print unique lines" U_NL, stdout);
    fputs("     -i     ignore differences in case when comparing" U_NL, stdout);
    fputs("     -f N   avoid comparing the first N fields" U_NL, stdout);
    fputs("     -s N   avoid comparing the first N characters" U_NL, stdout);
    fputs("     -w N   compare no more than N characters in lines" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    read_line
// Description: Read one line without its end (CR, LF or CR LF).
// Parameter:   FILE *input                             open input
//              char *line                              receives the line (LINE_MAX_BYTES)
// Return:      int                                     1 if a line was read, 0 at the end
//-------------------------------------------------------------------------------------------------
static int read_line(FILE *input, char *line)
{
    int value;
    int length = 0;

    value = fgetc(input);
    if (value == EOF) return 0;
    while (value != EOF && value != '\015' && value != '\012') {
        if (length < LINE_MAX_BYTES - 1) line[length++] = (char)value;
        value = fgetc(input);
    }
    if (value == '\015') {
        value = fgetc(input);
        if (value != '\012' && value != EOF) ungetc(value, input);
    }
    line[length] = 0;
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    key_start
// Description: Start of the part of a line that is compared (after -f fields and -s chars).
// Parameter:   const char *line                        line
//              const struct options *options           command line options
// Return:      const char *                            pointer into line
//-------------------------------------------------------------------------------------------------
static const char *key_start(const char *line, const struct options *options)
{
    int field;
    int skip;

    for (field = 0; field < options->skip_fields && *line; ++field) {
        while (*line == ' ' || *line == '\t') ++line;
        while (*line && *line != ' ' && *line != '\t') ++line;
    }
    for (skip = 0; skip < options->skip_chars && *line; ++skip) ++line;
    return line;
}

//-------------------------------------------------------------------------------------------------
// Function:    same_line
// Description: Compare two lines as the options say.
// Parameter:   const char *first                       first line
//              const char *second                      second line
//              const struct options *options           command line options
// Return:      int                                     1 if the lines count as equal
//-------------------------------------------------------------------------------------------------
static int same_line(const char *first, const char *second, const struct options *options)
{
    int compared = 0;
    int a;
    int b;

    first = key_start(first, options);
    second = key_start(second, options);
    for (;;) {
        if (options->check_chars > 0 && compared == options->check_chars) return 1;
        a = (unsigned char)*first++;
        b = (unsigned char)*second++;
        if (options->ignore_case) {
            a = tolower(a);
            b = tolower(b);
        }
        if (a != b) return 0;
        if (a == 0) return 1;
        ++compared;
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    emit
// Description: Write the line of a finished group if the options select it.
// Parameter:   FILE *output                            output
//              const char *line                        line of the group
//              int32_t count                           number of lines in the group
//              const struct options *options           command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void emit(FILE *output, const char *line, int32_t count, const struct options *options)
{
    if (options->repeated && count < 2) return;
    if (options->unique && count > 1) return;
    if (options->count) fprintf(output, "%7d ", (int)count);
    fputs(line, output);
    fputs(U_NL, output);
}

//-------------------------------------------------------------------------------------------------
// Function:    number_argument
// Description: Value of an option with a number (-f N, -fN).
// Parameter:   char **argv                             arguments
//              int *arg                                index of the option, advanced if the
//                                                      value is the next argument
//              int argc                                number of arguments
//              const char *rest                        text after the option letter
//              int *value                              receives the number
// Return:      int                                     1 on success, 0 if it is missing
//-------------------------------------------------------------------------------------------------
static int number_argument(char **argv, int *arg, int argc, const char *rest, int *value)
{
    if (*rest == 0) {
        if (*arg + 1 >= argc) return 0;
        *arg = *arg + 1;
        rest = argv[*arg];
    }
    if (*rest < '0' || *rest > '9') return 0;
    *value = atoi(rest);
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and filter the input.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error, 2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct options options;
    FILE *input = stdin;
    FILE *output = stdout;
    const char *names[2];
    const char *text;
    int name_count = 0;
    int arg;
    int32_t count;
    int value;

    memset(&Q9G, 0, sizeof Q9G);                // the tool storage is not cleared (x86, ESP32)
    memset(&options, 0, sizeof options);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] != '-' || text[1] == 0) {
            if (name_count == 2) {
                fprintf(stderr, "uniq: extra operand '%s'" U_NL, text);
                return 2;
            }
            names[name_count++] = text;
            continue;
        }
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'c': options.count = 1; break;
            case 'd': options.repeated = 1; break;
            case 'u': options.unique = 1; break;
            case 'i': options.ignore_case = 1; break;
            case 'f':
            case 's':
            case 'w':
                if (!number_argument(argv, &arg, argc, text + 1, &value)) {
                    fprintf(stderr, "uniq: option -%c needs a number" U_NL, *text);
                    return 2;
                }
                if (*text == 'f') options.skip_fields = value;
                else if (*text == 's') options.skip_chars = value;
                else options.check_chars = value;
                text = " ";             // value consumed: stop scanning this argument
                break;
            default: return u_bad_option("uniq", *text);
            }
            if (*text == ' ') break;
        }
    }
    if (name_count > 0 && strcmp(names[0], "-") != 0) {
        input = fopen(names[0], "r");
        if (input == NULL) {
            u_fail("uniq", "cannot open", names[0], 0);
            return 1;
        }
    }
    if (name_count > 1) {
        output = fopen(names[1], "w");
        if (output == NULL) {
            u_fail("uniq", "cannot create", names[1], 0);
            return 1;
        }
    }
    // On the heap: 8 KB of static data do not fit the data windows of RV64 nor the tool storage.
    Q9G.current = malloc(LINE_MAX_BYTES);
    Q9G.next_line = malloc(LINE_MAX_BYTES);
    if (Q9G.current == NULL || Q9G.next_line == NULL) {
        u_fail("uniq", "out of memory", "", 0);
        return 1;
    }
    if (read_line(input, Q9G.current)) {
        count = 1;
        while (read_line(input, Q9G.next_line)) {
            if (same_line(Q9G.current, Q9G.next_line, &options)) {
                ++count;
                continue;
            }
            emit(output, Q9G.current, count, &options);
            strcpy(Q9G.current, Q9G.next_line);
            count = 1;
        }
        emit(output, Q9G.current, count, &options);
    }
    if (input != stdin) fclose(input);
    if (output != stdout) fclose(output);
    free(Q9G.current);
    free(Q9G.next_line);
    return 0;
}
