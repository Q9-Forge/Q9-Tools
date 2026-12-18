//-------------------------------------------------------------------------------------------------
// File:        md.c
//
// Description: Minimal Markdown viewer for the terminal (ANSI bold, italic, underline, colors).
//              Reads files or standard input. Use -r for plain text without ANSI escapes.
// Owner:       afoe
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//-------------------------------------------------------------------------------------------------

#include "../../include/q9_tool_abi.h"
#if Q9_TOOL_RUNTIME
#include <modes.h>
#endif
#include "../../UNIX/common/unix.h"
#include "../../UNIX/common/mdrender.h"

static void usage(void)
{
    fputs("Usage:    md [-r] [file ...]" U_NL, stdout);
    fputs("Purpose:  render Markdown for the terminal (ANSI bold/italic/color)" U_NL, stdout);
    fputs("     -r   plain output without ANSI escape sequences" U_NL, stdout);
    fputs("     -?   display this help" U_NL, stdout);
    fputs("Combine with more to page:  md /dd/SYS/MAN/dir | more" U_NL, stdout);
}

int main(int argc, char **argv)
{
    int ansi = 1;
    int files = 0;
    int status = 0;
    int arg;

    for (arg = 1; arg < argc; ++arg) {
        const char *text = argv[arg];
        if (text[0] != '-' || text[1] == 0) continue;
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'r': ansi = 0; break;
            default: return u_bad_option("md", *text);
            }
        }
    }

    for (arg = 1; arg < argc; ++arg) {
        FILE *fp;
        if (argv[arg][0] == '-' && argv[arg][1] != 0) continue;
        ++files;
        if (strcmp(argv[arg], "-") == 0) {
            md_render_file(stdin, stdout, ansi);
            continue;
        }
        fp = fopen(argv[arg], "r");
        if (fp == NULL) {
            u_fail("md", "cannot open", argv[arg], 0);
            status = 1;
            continue;
        }
        md_render_file(fp, stdout, ansi);
        fclose(fp);
    }

    if (files == 0) {
        md_render_file(stdin, stdout, ansi);
    }
    return status;
}
