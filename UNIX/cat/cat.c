//-------------------------------------------------------------------------------------------------
// File:        cat.c
//
// Description: Concatenate files to standard output (UNIX cat) with the usual options for line
//              numbers, squeezing empty lines and making control characters visible.
// Owner:       afoe / ada
// Version:     0.12
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-08| 0.10| Initial version                                                          | ada
// 26-12-13| 0.11| File-scope variables in struct q9_globals (Q9G) for x86 and ESP32        | afoe
// 26-12-30| 0.12| Lines that end with LF start at the left margin on a terminal            | cla
//---------+-----+--------------------------------------------------------------------------+------

#include "../common/unix.h"
#if !(defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME)
extern int _os_getstat(int, int, char *);
#endif

// Command line options.
struct options {
    int number;                 // -n: number all lines
    int number_nonblank;        // -b: number non-empty lines
    int squeeze;                // -s: squeeze runs of empty lines
    int show_ends;              // -E: '$' at the end of each line
    int show_tabs;              // -T: tabs as ^I
    int show_nonprinting;       // -v: other control characters as ^X and M-
};

// State that continues across files, as in UNIX cat.
#include "../../include/q9_globals.h"

struct q9_globals {
    int32_t line_number;     // number of the last numbered line
    int at_line_start;   // the next character starts a line
    int empty_lines;         // empty lines seen in a row
    int terminal;            // standard output is a terminal
    int after_cr;            // the last character was CR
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
    fputs("Usage:    cat [-AbeEnstTuv] [file ...]" U_NL, stdout);
    fputs("Purpose:  concatenate files to standard output ('-' or no file: standard input)" U_NL,
          stdout);
    fputs("     -A   same as -vET" U_NL, stdout);
    fputs("     -b   number non-empty output lines" U_NL, stdout);
    fputs("     -e   same as -vE" U_NL, stdout);
    fputs("     -E   display $ at the end of each line" U_NL, stdout);
    fputs("     -n   number all output lines" U_NL, stdout);
    fputs("     -s   squeeze repeated empty lines" U_NL, stdout);
    fputs("     -t   same as -vT" U_NL, stdout);
    fputs("     -T   display tab characters as ^I" U_NL, stdout);
    fputs("     -u   ignored (output is unbuffered enough)" U_NL, stdout);
    fputs("     -v   display control characters with ^ and M- notation" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    stdout_is_terminal
// Description: Check if standard output is an SCF path.
// Parameter:   void                                    no parameter
// Return:      int                                     1 for a terminal, 0 for a file or pipe
//-------------------------------------------------------------------------------------------------
static int stdout_is_terminal(void)
{
#if defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME
    return isatty(1);
#else
    char options[128];
    return _os_getstat(1, 0, options) == 0 && options[0] == 0;
#endif
}

//-------------------------------------------------------------------------------------------------
// Function:    put_visible
// Description: Write one character in the notation of -v/-T.
// Parameter:   int value                               character
//              const struct options *options           command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void put_visible(int value, const struct options *options)
{
    if (value == '\t') {
        if (options->show_tabs) fputs("^I", stdout);
        else putchar(value);
        return;
    }
    if (!options->show_nonprinting) {
        putchar(value);
        return;
    }
    if (value >= 128) {
        fputs("M-", stdout);
        value -= 128;
    }
    if (value < 32) {
        putchar('^');
        putchar(value + 64);
    } else if (value == 127) {
        fputs("^?", stdout);
    } else {
        putchar(value);
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    for_terminal
// Description: Replace the line ends LF and CR LF by CR, which starts a new line on a Q9 terminal.
//              Files and pipes get the bytes unchanged.
// Parameter:   char *buffer                            text, changed in place
//              size_t count                            number of bytes
// Return:      size_t                                  number of bytes to write
//-------------------------------------------------------------------------------------------------
static size_t for_terminal(char *buffer, size_t count)
{
    size_t from, to = 0;

    if (!Q9G.terminal) return count;
    for (from = 0; from < count; ++from) {
        char value = buffer[from];
        int paired = value == '\012' && Q9G.after_cr;
        Q9G.after_cr = value == '\015';
        if (!paired) buffer[to++] = value == '\012' ? '\015' : value;
    }
    return to;
}

//-------------------------------------------------------------------------------------------------
// Function:    cat_stream
// Description: Copy one input stream to standard output, applying the options. A line ends
//              with CR (Q9) or LF; the end character is only changed for a terminal.
// Parameter:   FILE *input                             open input
//              const struct options *options           command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void cat_stream(FILE *input, const struct options *options)
{
    char buffer[512];
    size_t count;
    int value;
    int plain;

    plain = !options->number && !options->number_nonblank && !options->squeeze &&
            !options->show_ends && !options->show_tabs && !options->show_nonprinting;
    if (plain) {
        while ((count = fread(buffer, 1, sizeof buffer, input)) > 0) {
            count = for_terminal(buffer, count);
            if (count > 0) fwrite(buffer, 1, count, stdout);
        }
        return;
    }
    while ((value = fgetc(input)) != EOF) {
        buffer[0] = (char)value;
        if (for_terminal(buffer, 1) == 0) continue;
        value = (unsigned char)buffer[0];
        if (value == '\015' || value == '\012') {
            if (Q9G.at_line_start) {
                if (options->squeeze && ++Q9G.empty_lines > 1) continue;
                if (options->number && !options->number_nonblank) printf("%6d\t", (int)++Q9G.line_number);
            }
            if (options->show_ends) putchar('$');
            putchar(value);
            Q9G.at_line_start = 1;
            continue;
        }
        if (Q9G.at_line_start) {
            Q9G.empty_lines = 0;
            if (options->number || options->number_nonblank) printf("%6d\t", (int)++Q9G.line_number);
            Q9G.at_line_start = 0;
        }
        put_visible(value, options);
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and copy every file (or standard input) to standard output.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 if a file failed
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct options options;
    FILE *input;
    const char *text;
    int arg;
    int files = 0;
    int status = 0;
    int options_done = 0;

    memset(&Q9G, 0, sizeof Q9G);                // the tool storage is not cleared (x86, ESP32)
    Q9G.at_line_start = 1;
    Q9G.terminal = stdout_is_terminal();
    memset(&options, 0, sizeof options);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (options_done || text[0] != '-' || text[1] == 0) continue;
        if (strcmp(text, "--") == 0) { options_done = 1; continue; }
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'A': options.show_nonprinting = 1; options.show_ends = 1; options.show_tabs = 1; break;
            case 'b': options.number_nonblank = 1; break;
            case 'e': options.show_nonprinting = 1; options.show_ends = 1; break;
            case 'E': options.show_ends = 1; break;
            case 'n': options.number = 1; break;
            case 's': options.squeeze = 1; break;
            case 't': options.show_nonprinting = 1; options.show_tabs = 1; break;
            case 'T': options.show_tabs = 1; break;
            case 'u': break;
            case 'v': options.show_nonprinting = 1; break;
            default: return u_bad_option("cat", *text);
            }
        }
    }
    options_done = 0;
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (!options_done && strcmp(text, "--") == 0) { options_done = 1; continue; }
        if (!options_done && text[0] == '-' && text[1] != 0) continue;
        ++files;
        if (strcmp(text, "-") == 0) {
            cat_stream(stdin, &options);
            continue;
        }
        input = fopen(text, "r");
        if (input == NULL) {
            u_fail("cat", "cannot open", text, 0);
            status = 1;
            continue;
        }
        cat_stream(input, &options);
        fclose(input);
    }
    if (files == 0) cat_stream(stdin, &options);
    fflush(stdout);
    return status;
}
