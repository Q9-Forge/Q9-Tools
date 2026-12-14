//-------------------------------------------------------------------------------------------------
// File:        more.c
//
// Description: Interactive terminal pager (more/less subset). Displays files or piped input one
//              screen at a time with cursor-key scrolling (Up/Down/PgUp/PgDn), Space, Enter,
//              b/d/u/g/G, and q. Reads keys directly from /term so it works cleanly in pipelines
//              such as "man dir | more" or "md /dd/SYS/MAN/DE/dir.1 | more".
// Owner:       afoe
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//-------------------------------------------------------------------------------------------------

#include "../../include/q9_tool_abi.h"
#include "../common/unix.h"
#if Q9_TOOL_RUNTIME
#include <modes.h>
#include <signal.h>
#endif

#define DEFAULT_LINES   23
#define MAX_BUF_LINES   4096
#define LINE_BUF_MAX    512

static void usage(void)
{
    fputs("Usage:    more [-n lines] [file ...]" U_NL, stdout);
    fputs("Purpose:  display text one screen at a time with cursor scrolling" U_NL, stdout);
    fputs("     -n N   set screen height to N lines (default 23 or $LINES - 1)" U_NL, stdout);
    fputs("     -?     display this help" U_NL, stdout);
    fputs("Keys:  Down/Enter/j = line down, Up/k = line up, Space/PgDn = page down," U_NL, stdout);
    fputs("       b/PgUp = page up, d/u = half page, g/G = top/bottom, q = quit" U_NL, stdout);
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
    if (!t->open) return 'q';
    if (_os_read(t->path, &ch, &count) != 0 || count == 0) return 'q';
    return (int)ch;
#else
    int c;
    if (!t->fp) return 'q';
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

static int tty_getch_timeout(struct pager_tty *t, int max_ticks)
{
#if Q9_TOOL_RUNTIME
    int tries;
    if (!t->open) return -1;
    for (tries = 0; tries < max_ticks; tries++) {
        u_int32 avail = 0;
        if (_os_gs_ready(t->path, &avail) == 0 && avail > 0) {
            return tty_getch(t);
        }
        {
            u_int32 one = 1;
            _os_sleep(&one);
        }
    }
    return -1;
#else
    (void)t;
    (void)max_ticks;
    return -1;
#endif
}

// Query actual terminal height via ANSI DSR (\033[999;999H\033[6n -> \033[rows;colsR).
// Returns rows - 1 on success, or 0 if the terminal does not answer in time.
static int detect_terminal_lines(struct pager_tty *t)
{
    int ch;
    int rows = 0;

    if (!tty_available(t)) return 0;
    fputs("\0337\033[999;999H\033[6n\0338", stdout);
    fflush(stdout);
    ch = tty_getch_timeout(t, 30);
    if (ch != 27) return 0;
    ch = tty_getch_timeout(t, 10);
    if (ch != '[') return 0;
    while ((ch = tty_getch_timeout(t, 10)) >= '0' && ch <= '9') {
        rows = rows * 10 + (ch - '0');
    }
    if (ch != ';') return 0;
    while ((ch = tty_getch_timeout(t, 10)) >= '0' && ch <= '9') {
        // skip columns
    }
    if (ch != 'R' || rows < 4 || rows > 200) return 0;
    return rows - 1;
}

enum pager_key {
    KEY_NONE = 0,
    KEY_QUIT,
    KEY_DOWN,
    KEY_UP,
    KEY_PGDN,
    KEY_PGUP,
    KEY_HALF_DN,
    KEY_HALF_UP,
    KEY_TOP,
    KEY_BOTTOM
};

static enum pager_key read_key(struct pager_tty *t)
{
    int ch = tty_getch(t);

    if (ch == 'q' || ch == 'Q' || ch == 3) return KEY_QUIT;
    if (ch == ' ' || ch == 'f' || ch == 'F') return KEY_PGDN;
    if (ch == 'b' || ch == 'B') return KEY_PGUP;
    if (ch == '\r' || ch == '\n' || ch == 'j' || ch == 'J') return KEY_DOWN;
    if (ch == 'k' || ch == 'K') return KEY_UP;
    if (ch == 'd' || ch == 'D') return KEY_HALF_DN;
    if (ch == 'u' || ch == 'U') return KEY_HALF_UP;
    if (ch == 'g') return KEY_TOP;
    if (ch == 'G') return KEY_BOTTOM;
    if (ch == 27) {
        int s1 = tty_getch(t);
        if (s1 == '[' || s1 == 'O') {
            int s2 = tty_getch(t);
            if (s2 == 'A') return KEY_UP;
            if (s2 == 'B') return KEY_DOWN;
            if (s2 == 'H') return KEY_TOP;
            if (s2 == 'F') return KEY_BOTTOM;
            if (s2 >= '1' && s2 <= '6') {
                int s3 = tty_getch(t);
                if (s3 == '~') {
                    if (s2 == '5') return KEY_PGUP;
                    if (s2 == '6') return KEY_PGDN;
                    if (s2 == '1') return KEY_TOP;
                    if (s2 == '4') return KEY_BOTTOM;
                }
            }
        }
    }
    return KEY_NONE;
}

struct line_buf {
    char *text;
    size_t text_len;
    size_t text_cap;
    size_t *offsets;
    int count;
    int cap;
};

static int lines_grow_text(struct line_buf *lb, size_t extra)
{
    size_t need = lb->text_len + extra;
    size_t newcap;
    char *grown;

    if (need <= lb->text_cap) return 1;
    newcap = lb->text_cap ? lb->text_cap * 2 : 16384;
    while (newcap < need) newcap *= 2;
    grown = (char *)malloc(newcap);
    if (!grown) return 0;
    if (lb->text) {
        memcpy(grown, lb->text, lb->text_len);
        free(lb->text);
    }
    lb->text = grown;
    lb->text_cap = newcap;
    return 1;
}

static void lines_append(struct line_buf *lb, const char *line, size_t n)
{
    if (lb->count >= MAX_BUF_LINES) return;
    if (lb->count == lb->cap) {
        int newcap = lb->cap ? lb->cap * 2 : 256;
        size_t *grown = (size_t *)malloc((size_t)newcap * sizeof(size_t));
        if (!grown) return;
        if (lb->offsets) {
            memcpy(grown, lb->offsets, (size_t)lb->count * sizeof(size_t));
            free(lb->offsets);
        }
        lb->offsets = grown;
        lb->cap = newcap;
    }
    if (!lines_grow_text(lb, n + 1)) return;
    lb->offsets[lb->count++] = lb->text_len;
    memcpy(lb->text + lb->text_len, line, n);
    lb->text[lb->text_len + n] = 0;
    lb->text_len += n + 1;
}

static const char *lines_at(const struct line_buf *lb, int idx)
{
    return lb->text + lb->offsets[idx];
}

static void lines_read(struct line_buf *lb, FILE *in)
{
    char buf[LINE_BUF_MAX];
    size_t len = 0;
    int c;
    int prev = 0;

    while ((c = fgetc(in)) != EOF) {
        if (c == '\012' && prev == '\015') {
            prev = c;
            continue;
        }
        prev = c;
        if (c == '\015' || c == '\012') {
            lines_append(lb, buf, len);
            len = 0;
            continue;
        }
        if (len + 1 < sizeof buf) {
            buf[len++] = (char)c;
        }
    }
    if (len > 0) {
        lines_append(lb, buf, len);
    }
}

static void lines_free(struct line_buf *lb)
{
    free(lb->text);
    free(lb->offsets);
    lb->text = NULL;
    lb->text_len = 0;
    lb->text_cap = 0;
    lb->offsets = NULL;
    lb->count = 0;
    lb->cap = 0;
}

static void draw_status(int top, int page_lines, int total)
{
    int last = top + page_lines;
    if (last > total) last = total;
    printf("\033[1G\033[K\033[7m--More-- (%d-%d/%d) [Arrows/Space/b/q]\033[0m",
           top + 1, last, total);
    fflush(stdout);
}

static void draw_screen(struct line_buf *lb, int top, int page_lines, int clear_first)
{
    int i;
    int end = top + page_lines;

    if (end > lb->count) end = lb->count;
    if (clear_first) {
        fputs("\033[H\033[2J", stdout);
    }
    for (i = top; i < end; i++) {
        fputs(lines_at(lb, i), stdout);
        putchar('\015');
    }
    draw_status(top, page_lines, lb->count);
}

static void run_pager(struct line_buf *lb, struct pager_tty *tty, int page_lines)
{
    int i;
    int top = 0;
    int max_top;

    if (lb->count == 0) return;
    if (!tty_available(tty) || lb->count <= page_lines) {
        for (i = 0; i < lb->count; i++) {
            fputs(lines_at(lb, i), stdout);
            putchar('\015');
        }
        fflush(stdout);
        return;
    }

    max_top = lb->count - page_lines;
    if (max_top < 0) max_top = 0;
    draw_screen(lb, top, page_lines, 1);

    for (;;) {
        enum pager_key k = read_key(tty);
        int next = top;
        int half = (page_lines > 2) ? (page_lines / 2) : 1;

        if (k == KEY_QUIT) {
            fputs("\033[1G\033[K", stdout);
            fflush(stdout);
            return;
        }
        if (k == KEY_NONE) continue;
        if (k == KEY_DOWN) next = top + 1;
        else if (k == KEY_UP) next = top - 1;
        else if (k == KEY_PGDN) next = top + page_lines;
        else if (k == KEY_PGUP) next = top - page_lines;
        else if (k == KEY_HALF_DN) next = top + half;
        else if (k == KEY_HALF_UP) next = top - half;
        else if (k == KEY_TOP) next = 0;
        else if (k == KEY_BOTTOM) next = max_top;

        if (next < 0) next = 0;
        if (next > max_top) next = max_top;
        if (next == top) {
            if (k == KEY_PGDN && top == max_top) {
                fputs("\033[1G\033[K", stdout);
                fflush(stdout);
                return;
            }
            continue;
        }
        top = next;
        draw_screen(lb, top, page_lines, 1);
    }
}

int main(int argc, char **argv)
{
    int page_lines = 0;
    const char *env_lines = getenv("TERMROWS");
    struct pager_tty tty;
    struct line_buf lb;
    int files = 0;
    int status = 0;
    int arg;

    if (env_lines == NULL) env_lines = getenv("LINES");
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

    memset(&lb, 0, sizeof lb);
    for (arg = 1; arg < argc; ++arg) {
        FILE *fp;
        if (strcmp(argv[arg], "-n") == 0) {
            ++arg;
            continue;
        }
        if (argv[arg][0] == '-' && argv[arg][1] != 0) continue;
        ++files;
        if (strcmp(argv[arg], "-") == 0) {
            lines_read(&lb, stdin);
            continue;
        }
        fp = fopen(argv[arg], "r");
        if (fp == NULL) {
            u_fail("more", "cannot open", argv[arg], 0);
            status = 1;
            continue;
        }
        lines_read(&lb, fp);
        fclose(fp);
    }

    if (files == 0) {
        lines_read(&lb, stdin);
    }

    tty_open(&tty);
    if (page_lines <= 0) {
        page_lines = detect_terminal_lines(&tty);
        if (page_lines <= 0) page_lines = DEFAULT_LINES;
    }
    run_pager(&lb, &tty, page_lines);
    tty_close(&tty);
    lines_free(&lb);
    return status;
}
