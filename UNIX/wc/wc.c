//-------------------------------------------------------------------------------------------------
// File:        wc.c
//
// Description: Count lines, words and bytes of files (UNIX wc) with the usual column options
//              and a total line for several files.
// Owner:       afoe / ada
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-08| 0.10| Initial version                                                          | ada
//---------+-----+--------------------------------------------------------------------------+------

#include "../common/unix.h"

// Counts of one file or of the total.
struct counts {
    uint32_t lines;             // line ends (CR, LF; CR LF counts once)
    uint32_t words;             // words separated by white space
    uint32_t bytes;             // bytes
    uint32_t chars;             // characters (single-byte character set: same as bytes)
    uint32_t longest;           // length of the longest line
};

// Selected columns.
struct options {
    int lines;                  // -l
    int words;                  // -w
    int bytes;                  // -c
    int chars;                  // -m
    int longest;                // -L
};

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    wc [-clmwL] [file ...]" U_NL, stdout);
    fputs("Purpose:  print line, word and byte counts ('-' or no file: standard input)" U_NL,
          stdout);
    fputs("     -c   print the byte counts" U_NL, stdout);
    fputs("     -l   print the line counts" U_NL, stdout);
    fputs("     -m   print the character counts" U_NL, stdout);
    fputs("     -w   print the word counts" U_NL, stdout);
    fputs("     -L   print the length of the longest line" U_NL, stdout);
    fputs("Without options: lines, words and bytes." U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    count_stream
// Description: Count one input stream.
// Parameter:   FILE *input                             open input
//              struct counts *counts                   receives the counts
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void count_stream(FILE *input, struct counts *counts)
{
    int value;
    int previous = 0;
    int in_word = 0;
    uint32_t column = 0;

    memset(counts, 0, sizeof *counts);
    while ((value = fgetc(input)) != EOF) {
        ++counts->bytes;
        if (value == '\015' || value == '\012') {
            if (!(value == '\012' && previous == '\015')) ++counts->lines;
            if (column > counts->longest) counts->longest = column;
            column = 0;
        } else if (value == '\t') {
            column = (column / 8 + 1) * 8;
        } else {
            ++column;
        }
        if (value == ' ' || value == '\t' || value == '\015' || value == '\012' || value == '\f' ||
            value == '\v') {
            in_word = 0;
        } else if (!in_word) {
            ++counts->words;
            in_word = 1;
        }
        previous = value;
    }
    if (column > counts->longest) counts->longest = column;
    counts->chars = counts->bytes;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_counts
// Description: Print the selected columns and the name.
// Parameter:   const struct counts *counts             counts
//              const struct options *options           selected columns
//              const char *name                        name, NULL for standard input
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_counts(const struct counts *counts, const struct options *options,
                         const char *name)
{
    if (options->lines) printf("%8u", (unsigned int)counts->lines);
    if (options->words) printf("%8u", (unsigned int)counts->words);
    if (options->chars) printf("%8u", (unsigned int)counts->chars);
    if (options->bytes) printf("%8u", (unsigned int)counts->bytes);
    if (options->longest) printf("%8u", (unsigned int)counts->longest);
    if (name != NULL) printf(" %s", name);
    fputs(U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options, count every file and print a total for several files.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 if a file failed
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct options options;
    struct counts counts;
    struct counts total;
    FILE *input;
    const char *text;
    int arg;
    int files = 0;
    int status = 0;
    int options_done = 0;

    memset(&options, 0, sizeof options);
    memset(&total, 0, sizeof total);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (options_done || text[0] != '-' || text[1] == 0) continue;
        if (strcmp(text, "--") == 0) { options_done = 1; continue; }
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'c': options.bytes = 1; break;
            case 'l': options.lines = 1; break;
            case 'm': options.chars = 1; break;
            case 'w': options.words = 1; break;
            case 'L': options.longest = 1; break;
            default: return u_bad_option("wc", *text);
            }
        }
    }
    if (!options.bytes && !options.lines && !options.chars && !options.words && !options.longest) {
        options.lines = 1;
        options.words = 1;
        options.bytes = 1;
    }
    options_done = 0;
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (!options_done && strcmp(text, "--") == 0) { options_done = 1; continue; }
        if (!options_done && text[0] == '-' && text[1] != 0) continue;
        ++files;
        if (strcmp(text, "-") == 0) {
            count_stream(stdin, &counts);
        } else {
            input = fopen(text, "r");
            if (input == NULL) {
                u_fail("wc", "cannot open", text, 0);
                status = 1;
                continue;
            }
            count_stream(input, &counts);
            fclose(input);
        }
        print_counts(&counts, &options, text);
        total.lines += counts.lines;
        total.words += counts.words;
        total.bytes += counts.bytes;
        total.chars += counts.chars;
        if (counts.longest > total.longest) total.longest = counts.longest;
    }
    if (files == 0) {
        count_stream(stdin, &counts);
        print_counts(&counts, &options, NULL);
    } else if (files > 1) {
        print_counts(&total, &options, "total");
    }
    return status;
}
