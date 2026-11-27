//-------------------------------------------------------------------------------------------------
// File:        echo.c
//
// Description: Write the command line text, or lines from a file or standard input, to
//              standard output.
// Owner:       afoe / cla
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-11-25| 0.10| Initial version                                                          | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>

// Line end on Q9: a single carriage return.
#define CR '\015'

struct echo_options {
    int one_per_line;           // -n: every word on its own line
    int final_return;           // cleared by -r: no line end after the last word
};

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the command syntax and options to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   echo [<options>] [<text>]\015", stdout);
    fputs("Writes the text to standard output.\015", stdout);
    fputs("  -n         put each word on a line of its own\015", stdout);
    fputs("  -r         leave out the line end after the text\015", stdout);
    fputs("  -z         take the text from standard input\015", stdout);
    fputs("  -z=<file>  take the text from <file>\015", stdout);
    fputs("  -?         show this help\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    put_word
// Description: Write one word, preceded by a separator unless it is the first word.
//              The separator is a space, or a line end with -n.
// Parameter:   const char *word                        text to write
//              int first                               1 for the first word of the output
//              const struct echo_options *options      command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void put_word(const char *word, int first, const struct echo_options *options)
{
    if (!first)
        putchar(options->one_per_line ? CR : ' ');
    fputs(word, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    echo_stream
// Description: Copy the lines of an input stream to standard output. Each input line
//              counts as one word, so -n and -r work as for command line text.
// Parameter:   FILE *input                             stream to read
//              const struct echo_options *options      command line options
// Return:      int                                     number of lines written
//-------------------------------------------------------------------------------------------------
static int echo_stream(FILE *input, const struct echo_options *options)
{
    char line[256];
    char *end;
    int count;

    count = 0;
    while (fgets(line, sizeof line, input) != NULL) {
        // Drop the line end; put_word writes the separator itself.
        end = line + strlen(line);
        while (end > line && (end[-1] == CR || end[-1] == '\012'))
            --end;
        *end = '\0';
        put_word(line, count == 0, options);
        ++count;
    }
    return count;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Read the options, which may stand anywhere on the command line, then
//              write the text words or the lines of the -z input.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct echo_options options;
    const char *source;         // -z input: NULL none, "" standard input, else a file name
    FILE *input;
    int index;
    int words;

    options.one_per_line = 0;
    options.final_return = 1;
    source = NULL;

    for (index = 1; index < argc; ++index) {
        if (argv[index][0] != '-')
            continue;
        if (strcmp(argv[index], "-?") == 0) {
            usage();
            return 0;
        }
        if (strcmp(argv[index], "-n") == 0)
            options.one_per_line = 1;
        else if (strcmp(argv[index], "-r") == 0)
            options.final_return = 0;
        else if (strcmp(argv[index], "-z") == 0)
            source = "";
        else if (strncmp(argv[index], "-z=", 3) == 0 && argv[index][3] != '\0')
            source = argv[index] + 3;
        else {
            fprintf(stderr, "echo: unknown option %s\015", argv[index]);
            return 1;
        }
    }

    words = 0;
    if (source != NULL) {
        input = source[0] == '\0' ? stdin : fopen(source, "r");
        if (input == NULL) {
            fprintf(stderr, "echo: cannot open %s\015", source);
            return 1;
        }
        words = echo_stream(input, &options);
        if (input != stdin)
            fclose(input);
    } else {
        for (index = 1; index < argc; ++index) {
            if (argv[index][0] == '-')
                continue;
            put_word(argv[index], words == 0, &options);
            ++words;
        }
    }

    if (options.final_return)
        putchar(CR);
    return 0;
}
