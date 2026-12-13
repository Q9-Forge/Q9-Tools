//-------------------------------------------------------------------------------------------------
// File:        more.c
//
// Description: Simple terminal pager (UNIX more). Displays files or piped input one screen at a
//              time. Reads keystrokes directly from /term so it works cleanly in pipelines such
//              as "man dir | more" or "md /dd/SYS/MAN/dir | more".
// Owner:       afoe
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//-------------------------------------------------------------------------------------------------

#include "../../include/q9_tool_abi.h"
#include "../common/unix.h"
#if Q9_TOOL_RUNTIME
#include <modes.h>
#endif

#define DEFAULT_LINES   23
#define DEFAULT_COLS    80

static void usage(void)
{
    fputs("Usage:    more [-n lines] [file ...]" U_NL, stdout);
    fputs("Purpose:  display text one screen at a time" U_NL, stdout);
    fputs("     -n N   set screen height to N lines (default 23 or $LINES)" U_NL, stdout);
    fputs("     -?     display this help" U_NL, stdout);
    fputs("Keys:  Space = next page, Enter = next line, d = half page, q = quit" U_NL, stdout);
}

static int parse_positive(const char *s)
{
    int v = 0;

    if (!s || *s < '0' || *s > '9') return 0;
    while (*s >= '0' && *s <= '9') {
        v = v * 10 + (*s - '0');
        s++;
    }
    return (*s == 0 && v > 0) ? v : 0;
}

struct pager_tty {
#if Q9_TOOL_RUNTIME
    path_id path;
    int open;
#else
    FILE *fp;
#endif
};

static void tty_open(struct pager_tty *t)
{
    const char *term = getenv("TERM");
    const char *dev = (term && *term == '/') ? term : "/term";
#if Q9_TOOL_RUNTIME
    t->open = 0;
    t->path = 0;
    if (_os_open(dev, FAM_READ, &t->path) == 0) {
        t->open = 1;
    } else if (strcmp(dev, "/term") != 0 && _os_open("/term", FAM_READ, &t->path) == 0) {
        t->open = 1;
    }
#else
    t->fp = fopen(dev, "r");
    if (!t->fp && strcmp(dev, "/term") != 0) t->fp = fopen("/term", "r");
#endif
}

static void tty_close(struct pager_tty *t)
{
#if Q9_TOOL_RUNTIME
    if (t->open) {
        _os_close(t->path);
        t->open = 0;
    }
#else
    if (t->fp) {
        fclose(t->fp);
        t->fp = NULL;
    }
#endif
}

static int tty_getch(struct pager_tty *t)
{
#if Q9_TOOL_RUNTIME
    unsigned char ch = 0;
    u_int32 count = 1;
    if (!t->open) return ' ';
    if (_os_read(t->path, &ch, &count) != 0 || count == 0) return 'q';
    return (int)ch;
#else
    int c;
    if (!t->fp) return ' ';
    c = fgetc(t->fp);
    return (c == EOF) ? 'q' : c;
#endif
}

static int tty_available(struct pager_tty *t)
{
#if Q9_TOOL_RUNTIME
    return t->open;
#else
    return t->fp != NULL;
#endif
}

// Returns: 0 = quit, >0 = number of lines to display before next pause
static int prompt_more(struct pager_tty *t, int page_lines)
{
    int ch;

    if (!tty_available(t)) return page_lines;
    for (;;) {
        fputs("\033[7m--More--\033[0m", stdout);
        fflush(stdout);
        ch = tty_getch(t);
        fputs("\r\033[K", stdout);
        fflush(stdout);
        if (ch == 'q' || ch == 'Q' || ch == 3) return 0;
        if (ch == ' ') return page_lines;
        if (ch == '\r' || ch == '\n') return 1;
        if (ch == 'd' || ch == 'D') return (page_lines > 2) ? (page_lines / 2) : 1;
        if (ch == 'h' || ch == '?') {
            fputs("\033[7m[Space:page Enter:line d:half q:quit]\033[0m", stdout);
            fflush(stdout);
            ch = tty_getch(t);
            fputs("\r\033[K", stdout);
            fflush(stdout);
            if (ch == 'q' || ch == 'Q' || ch == 3) return 0;
            if (ch == ' ') return page_lines;
            if (ch == '\r' || ch == '\n') return 1;
            if (ch == 'd' || ch == 'D') return (page_lines > 2) ? (page_lines / 2) : 1;
        }
    }
}

static int page_stream(FILE *in, struct pager_tty *tty, int page_lines)
{
    int c;
    int prev = 0;
    int lines_left = page_lines;
    int col = 0;
    int in_esc = 0;

    while ((c = fgetc(in)) != EOF) {
        if (c == '\012' && prev == '\015') {
            prev = c;
            continue;
        }
        prev = c;

        if (c == '\015' || c == '\012') {
            putchar('\015');
            col = 0;
            in_esc = 0;
            lines_left--;
            if (lines_left <= 0) {
                lines_left = prompt_more(tty, page_lines);
                if (lines_left == 0) return 0;
            }
            continue;
        }

        putchar(c);
        if (in_esc) {
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) in_esc = 0;
            continue;
        }
        if (c == 27) {
            in_esc = 1;
            continue;
        }
        if (c == '\t') {
            col = (col + 8) & ~7;
        } else if (c >= 32 && c < 127) {
            col++;
        }
        if (col >= DEFAULT_COLS) {
            col = 0;
            lines_left--;
            if (lines_left <= 0) {
                lines_left = prompt_more(tty, page_lines);
                if (lines_left == 0) return 0;
            }
        }
    }
    fflush(stdout);
    return 1;
}

int main(int argc, char **argv)
{
    int page_lines = DEFAULT_LINES;
    const char *env_lines = getenv("LINES");
    struct pager_tty tty;
    int files = 0;
    int status = 0;
    int arg;

    if (env_lines != NULL) {
        int n = parse_positive(env_lines);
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
            int n = (arg + 1 < argc) ? parse_positive(argv[++arg]) : 0;
            if (n <= 0) {
                fputs("more: option -n needs a positive number" U_NL, stderr);
                return 2;
            }
            page_lines = n;
            continue;
        }
        if (text[1] == 'n' && text[2] != 0) {
            int n = parse_positive(text + 2);
            if (n <= 0) {
                fputs("more: invalid line count" U_NL, stderr);
                return 2;
            }
            page_lines = n;
            continue;
        }
        if (text[1] >= '0' && text[1] <= '9') {
            int n = parse_positive(text + 1);
            if (n <= 0) {
                fputs("more: invalid line count" U_NL, stderr);
                return 2;
            }
            page_lines = n;
            continue;
        }
        return u_bad_option("more", text[1]);
    }

    tty_open(&tty);
    for (arg = 1; arg < argc; ++arg) {
        FILE *fp;
        if (strcmp(argv[arg], "-n") == 0) {
            ++arg;
            continue;
        }
        if (argv[arg][0] == '-' && argv[arg][1] != 0) continue;
        ++files;
        if (strcmp(argv[arg], "-") == 0) {
            if (!page_stream(stdin, &tty, page_lines)) break;
            continue;
        }
        fp = fopen(argv[arg], "r");
        if (fp == NULL) {
            u_fail("more", "cannot open", argv[arg], 0);
            status = 1;
            continue;
        }
        if (!page_stream(fp, &tty, page_lines)) {
            fclose(fp);
            break;
        }
        fclose(fp);
    }

    if (files == 0) {
        page_stream(stdin, &tty, page_lines);
    }
    tty_close(&tty);
    return status;
}
