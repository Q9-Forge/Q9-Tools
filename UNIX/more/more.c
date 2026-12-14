//-------------------------------------------------------------------------------------------------
// File:        more.c
//
// Description: Interactive terminal pager (more/less subset). Displays files or piped input one
//              screen at a time with cursor-key scrolling (Up/Down/PgUp/PgDn), Space, Enter,
//              b/d/u/g/G, and q. Reads keys directly from /term so it works cleanly in pipelines
//              such as "man dir | more" or "md /dd/SYS/MAN/DE/dir.1 | more".
// Owner:       afoe
// Version:     0.12
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//-------------------------------------------------------------------------------------------------

#include "../../include/q9_tool_abi.h"
#include "../common/unix.h"
#include "../common/pager.h"

static void usage(void)
{
    fputs("Usage:    more [-n lines] [file ...]" U_NL, stdout);
    fputs("Purpose:  display text one screen at a time with cursor scrolling" U_NL, stdout);
    fputs("     -n N   set screen height to N lines (default 23 or $TERMROWS - 1)" U_NL, stdout);
    fputs("     -?     display this help" U_NL, stdout);
    fputs("Keys:  Down/Enter/j = line down, Up/k = line up, Space/PgDn = page down," U_NL, stdout);
    fputs("       b/PgUp = page up, d/u = half page, g/G = top/bottom, q = quit" U_NL, stdout);
}

int main(int argc, char **argv)
{
    int page_lines = 0;
    const char *env_lines = getenv("TERMROWS");
    struct pager_tty tty;
    struct pager_buf lb;
    int files = 0;
    int status = 0;
    int arg;

    if (env_lines == NULL) env_lines = getenv("LINES");
    if (env_lines != NULL) {
        int n = pager_parse_pos(env_lines);
        if (n > 2) page_lines = n - 1;
    }

    for (arg = 1; arg < argc; ++arg) {
        const char *text = argv[arg];
        if (text[0] != '-' || text[1] == 0) continue;
        if (strcmp(text, "-?") == 0) {
            usage();
            return 0;
        }
        if (strcmp(text, "-n") == 0) {
            int n = (arg + 1 < argc) ? pager_parse_pos(argv[++arg]) : 0;
            if (n <= 0) {
                fputs("more: option -n needs a positive number" U_NL, stderr);
                return 2;
            }
            page_lines = n;
            continue;
        }
        if (text[1] == 'n' && text[2] != 0) {
            int n = pager_parse_pos(text + 2);
            if (n <= 0) {
                fputs("more: option -n needs a positive number" U_NL, stderr);
                return 2;
            }
            page_lines = n;
            continue;
        }
        return u_bad_option("more", text[1]);
    }

    pager_buf_init(&lb);
    for (arg = 1; arg < argc; ++arg) {
        FILE *fp;
        if (strcmp(argv[arg], "-n") == 0) {
            ++arg;
            continue;
        }
        if (argv[arg][0] == '-' && argv[arg][1] != 0) continue;
        ++files;
        if (strcmp(argv[arg], "-") == 0) {
            pager_buf_read(&lb, stdin);
            continue;
        }
        fp = fopen(argv[arg], "r");
        if (fp == NULL) {
            u_fail("more", "cannot open", argv[arg], 0);
            status = 1;
            continue;
        }
        pager_buf_read(&lb, fp);
        fclose(fp);
    }

    if (files == 0) {
        pager_buf_read(&lb, stdin);
    }

    pager_tty_open(&tty);
    if (page_lines <= 0) {
        int rows = 0;
        if (pager_detect_size(&tty, &rows, NULL) && rows > 2) {
            page_lines = rows - 1;
        } else {
            page_lines = PAGER_DEFAULT_LINES;
        }
    }
    pager_run(&lb, &tty, page_lines, 0);
    pager_tty_close(&tty);
    pager_buf_free(&lb);
    return status;
}
