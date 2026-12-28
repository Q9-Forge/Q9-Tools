//-------------------------------------------------------------------------------------------------
// File:        pager.h
//
// Description: Shared interactive terminal pager (more/less subset) used by more and man.
//              Reads keys directly from /term, supports cursor keys, PgUp/PgDn, Space, Enter,
//              j/k/b/d/u/g/G/q, and detects live terminal size via ANSI DSR with TERMROWS/TERMCOLS
//              fallback. Uses a 2-block contiguous line buffer safe under Q9's 64-memblock limit.
// Owner:       afoe
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//-------------------------------------------------------------------------------------------------

#ifndef Q9_PAGER_H
#define Q9_PAGER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME
#include <modes.h>
#include <signal.h>
#else
#include <modes.h>
extern int _os_getstat(int, int, char *);
extern int _os_setstat(int, int, char *);
extern int _os_gs_ready(int, unsigned long *);
extern int _q9_sleep(unsigned long *);
#endif

#define PAGER_DEFAULT_LINES 23
#define PAGER_MAX_LINES     4096
#define PAGER_LINE_MAX      512

static int pager_parse_pos(const char *s)
{
    int v = 0;

    if (!s || *s < '0' || *s > '9') return 0;
    while (*s >= '0' && *s <= '9') {
        v = v * 10 + (*s - '0');
        s++;
    }
    return (*s == 0 && v > 0) ? v : 0;
}

static int pager_stdout_isatty(void)
{
#if defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME
    return isatty(1);
#else
    char opt[128];
    return _os_getstat(1, 0, opt) == 0 && opt[0] == 0;
#endif
}

struct pager_tty {
#if defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME
    path_id path;
    int open;
#else
    path_id path;
    int open;
    int raw;
    char saved[128];
#endif
};

static void pager_tty_open(struct pager_tty *t)
{
    const char *term = getenv("TERM");
    const char *dev = (term && *term == '/') ? term : "/term";
#if defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME
    t->open = 0;
    t->path = 0;
    if (_os_open(dev, FAM_READ, &t->path) == 0) {
        t->open = 1;
    } else if (strcmp(dev, "/term") != 0 && _os_open("/term", FAM_READ, &t->path) == 0) {
        t->open = 1;
    }
#else
    char opt[128];
    t->open = 0;
    t->raw = 0;
    t->path = 0;
    if (_os_open(dev, FAM_READ, &t->path) == 0) {
        t->open = 1;
    } else if (strcmp(dev, "/term") != 0 && _os_open("/term", FAM_READ, &t->path) == 0) {
        t->open = 1;
    }
    if (t->open && _os_getstat((int)t->path, 0, t->saved) == 0 && t->saved[0] == 0) {
        memcpy(opt, t->saved, sizeof(opt));
        opt[1] = 0;
        opt[4] = 0;
        opt[7] = 0;
        opt[12] = 0; /* PD_EOF = 0 so Escape sequences arrive intact */
        opt[15] = 0;
        opt[16] = 0;
        opt[17] = 0;
        opt[24] = 0;
        opt[25] = 0;
        if (_os_setstat((int)t->path, 0, opt) == 0) t->raw = 1;
    }
#endif
}

static void pager_tty_close(struct pager_tty *t)
{
#if defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME
    if (t->open) {
        _os_close(t->path);
        t->open = 0;
    }
#else
    if (t->open) {
        if (t->raw) {
            _os_setstat((int)t->path, 0, t->saved);
            t->raw = 0;
        }
        _os_close(t->path);
        t->open = 0;
    }
#endif
}

static int pager_tty_available(struct pager_tty *t)
{
    return t->open;
}

static int pager_tty_getch(struct pager_tty *t)
{
#if defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME
    unsigned char ch = 0;
    u_int32 count = 1;
    if (!t->open) return 'q';
    if (_os_read(t->path, &ch, &count) != 0 || count == 0) return 'q';
    return (int)ch;
#else
    unsigned char ch = 0;
    u_int32 count = 1;
    if (!t->open) return 'q';
    if (_os_read(t->path, (char *)&ch, &count) != 0 || count != 1) return 'q';
    return (int)ch;
#endif
}

static int pager_tty_getch_timeout(struct pager_tty *t, int max_ticks)
{
#if defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME
    int tries;
    if (!t->open) return -1;
    for (tries = 0; tries < max_ticks; tries++) {
        u_int32 avail = 0;
        if (_os_gs_ready(t->path, &avail) == 0 && avail > 0) {
            return pager_tty_getch(t);
        }
        {
            u_int32 one = 1;
            _os_sleep(&one);
        }
    }
    return -1;
#else
    int tries;
    if (!t->open) return -1;
    for (tries = 0; tries < max_ticks; tries++) {
        unsigned long avail = 0;
        unsigned long one = 1;
        if (_os_gs_ready((int)t->path, &avail) == 0 && avail > 0) {
            return pager_tty_getch(t);
        }
        _q9_sleep(&one);
    }
    return -1;
#endif
}

// Query live terminal dimensions via ANSI DSR (\0337\033[999;999H\033[6n\0338).
// Returns 1 on success and writes rows/cols if non-NULL.
static int pager_detect_size(struct pager_tty *t, int *out_rows, int *out_cols)
{
    int ch;
    int rows = 0;
    int cols = 0;

    if (!pager_tty_available(t)) return 0;
    fputs("\0337\033[999;999H\033[6n\0338", stdout);
    fflush(stdout);
    ch = pager_tty_getch_timeout(t, 25);
    if (ch != 27) return 0;
    ch = pager_tty_getch_timeout(t, 10);
    if (ch != '[') return 0;
    while ((ch = pager_tty_getch_timeout(t, 10)) >= '0' && ch <= '9') {
        rows = rows * 10 + (ch - '0');
    }
    if (ch != ';') return 0;
    while ((ch = pager_tty_getch_timeout(t, 10)) >= '0' && ch <= '9') {
        cols = cols * 10 + (ch - '0');
    }
    if (ch != 'R' || rows < 4 || rows > 300 || cols < 20 || cols > 400) return 0;
    if (out_rows) *out_rows = rows;
    if (out_cols) *out_cols = cols;
    return 1;
}

enum pager_key {
    PAGER_KEY_NONE = 0,
    PAGER_KEY_QUIT,
    PAGER_KEY_DOWN,
    PAGER_KEY_UP,
    PAGER_KEY_PGDN,
    PAGER_KEY_PGUP,
    PAGER_KEY_HALF_DN,
    PAGER_KEY_HALF_UP,
    PAGER_KEY_TOP,
    PAGER_KEY_BOTTOM
};

static enum pager_key pager_read_key(struct pager_tty *t)
{
    int ch = pager_tty_getch(t);

    if (ch == 'q' || ch == 'Q' || ch == 3) return PAGER_KEY_QUIT;
    if (ch == ' ' || ch == 'f' || ch == 'F') return PAGER_KEY_PGDN;
    if (ch == 'b' || ch == 'B') return PAGER_KEY_PGUP;
    if (ch == '\r' || ch == '\n' || ch == 'j' || ch == 'J') return PAGER_KEY_DOWN;
    if (ch == 'k' || ch == 'K') return PAGER_KEY_UP;
    if (ch == 'd' || ch == 'D') return PAGER_KEY_HALF_DN;
    if (ch == 'u' || ch == 'U') return PAGER_KEY_HALF_UP;
    if (ch == 'g') return PAGER_KEY_TOP;
    if (ch == 'G') return PAGER_KEY_BOTTOM;
    if (ch == 27) {
        int s1 = pager_tty_getch_timeout(t, 10);
        if (s1 == 'q' || s1 == 'Q' || s1 == 3) return PAGER_KEY_QUIT;
        if (s1 == '[' || s1 == 'O') {
            int s2 = pager_tty_getch_timeout(t, 10);
            if (s2 == 'q' || s2 == 'Q' || s2 == 3) return PAGER_KEY_QUIT;
            if (s2 == 'A') return PAGER_KEY_UP;
            if (s2 == 'B') return PAGER_KEY_DOWN;
            if (s2 == 'H') return PAGER_KEY_TOP;
            if (s2 == 'F') return PAGER_KEY_BOTTOM;
            if (s2 == '5' || s2 == '6' || s2 == '1' || s2 == '4') {
                int s3 = pager_tty_getch_timeout(t, 10);
                if (s3 == 'q' || s3 == 'Q' || s3 == 3) return PAGER_KEY_QUIT;
                if (s3 != '~') return PAGER_KEY_NONE;
                if (s2 == '5') return PAGER_KEY_PGUP;
                if (s2 == '6') return PAGER_KEY_PGDN;
                if (s2 == '1') return PAGER_KEY_TOP;
                if (s2 == '4') return PAGER_KEY_BOTTOM;
            }
        }
    }
    return PAGER_KEY_NONE;
}

struct pager_buf {
    char *text;
    size_t text_len;
    size_t text_cap;
    size_t *offsets;
    int count;
    int cap;
    int owns_text;
};

static void pager_buf_init(struct pager_buf *lb)
{
    memset(lb, 0, sizeof(*lb));
    lb->owns_text = 1;
}

static int pager_buf_grow_text(struct pager_buf *lb, size_t need)
{
    size_t newcap;
    char *grown;

    if (lb->text_len + need <= lb->text_cap) return 1;
    newcap = lb->text_cap ? (lb->text_cap * 2) : 8192;
    while (newcap < lb->text_len + need) newcap *= 2;
    grown = (char *)realloc(lb->text, newcap);
    if (!grown) return 0;
    lb->text = grown;
    lb->text_cap = newcap;
    return 1;
}

static void pager_buf_append(struct pager_buf *lb, const char *line, size_t n)
{
    if (lb->count >= PAGER_MAX_LINES) return;
    if (lb->count >= lb->cap) {
        int newcap = lb->cap ? (lb->cap * 2) : 256;
        size_t *grown;
        if (newcap > PAGER_MAX_LINES) newcap = PAGER_MAX_LINES;
        grown = (size_t *)realloc((char *)lb->offsets, (size_t)newcap * sizeof(size_t));
        if (!grown) return;
        lb->offsets = grown;
        lb->cap = newcap;
    }
    if (!pager_buf_grow_text(lb, n + 1)) return;
    lb->offsets[lb->count++] = lb->text_len;
    memcpy(lb->text + lb->text_len, line, n);
    lb->text[lb->text_len + n] = 0;
    lb->text_len += n + 1;
}

// Index an already-allocated CR-delimited text buffer in place (replaces '\015' with '\0').
static void pager_buf_index_mem(struct pager_buf *lb, char *buf, size_t len)
{
    size_t i = 0;
    size_t start = 0;

    memset(lb, 0, sizeof(*lb));
    lb->text = buf;
    lb->text_len = len;
    lb->text_cap = len;
    lb->owns_text = 0;

    while (i < len && lb->count < PAGER_MAX_LINES) {
        if (buf[i] == '\015' || buf[i] == '\012') {
            if (lb->count >= lb->cap) {
                int newcap = lb->cap ? (lb->cap * 2) : 256;
                size_t *grown;
                if (newcap > PAGER_MAX_LINES) newcap = PAGER_MAX_LINES;
                grown = (size_t *)realloc((char *)lb->offsets, (size_t)newcap * sizeof(size_t));
                if (!grown) break;
                lb->offsets = grown;
                lb->cap = newcap;
            }
            buf[i] = 0;
            lb->offsets[lb->count++] = start;
            if (i + 1 < len && buf[i + 1] == '\012') i++;
            start = i + 1;
        }
        i++;
    }
    if (start < len && lb->count < PAGER_MAX_LINES) {
        if (lb->count >= lb->cap) {
            int newcap = lb->cap ? (lb->cap * 2) : 256;
            size_t *grown = (size_t *)realloc((char *)lb->offsets, (size_t)newcap * sizeof(size_t));
            if (grown) {
                lb->offsets = grown;
                lb->cap = newcap;
            }
        }
        if (lb->count < lb->cap) {
            buf[len] = 0;
            lb->offsets[lb->count++] = start;
        }
    }
}

static void pager_buf_read(struct pager_buf *lb, FILE *in)
{
    char buf[PAGER_LINE_MAX];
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
            pager_buf_append(lb, buf, len);
            len = 0;
            continue;
        }
        if (len + 1 < sizeof buf) {
            buf[len++] = (char)c;
        }
    }
    if (len > 0) {
        pager_buf_append(lb, buf, len);
    }
}

static void pager_buf_free(struct pager_buf *lb)
{
    if (lb->owns_text) free(lb->text);
    free((char *)lb->offsets);
    memset(lb, 0, sizeof(*lb));
}

static const char *pager_buf_at(const struct pager_buf *lb, int idx)
{
    return lb->text + lb->offsets[idx];
}

static void pager_draw_status(int top, int page_lines, int total)
{
    int last = top + page_lines;
    if (last > total) last = total;
    printf("\033[1G\033[K\033[7m--More-- (%d-%d/%d) [Arrows/Space/b/q]\033[0m",
           top + 1, last, total);
    fflush(stdout);
}

static void pager_draw_screen(struct pager_buf *lb, int top, int page_lines)
{
    int i;
    int end = top + page_lines;

    if (end > lb->count) end = lb->count;
    fputs("\033[H\033[2J", stdout);
    for (i = top; i < end; i++) {
        fputs(pager_buf_at(lb, i), stdout);
        putchar('\015');
    }
    pager_draw_status(top, page_lines, lb->count);
}

static void pager_run(struct pager_buf *lb, struct pager_tty *tty, int page_lines, int clear_short)
{
    int i;
    int top = 0;
    int max_top;

    if (lb->count == 0) return;
    if (!pager_tty_available(tty) || lb->count <= page_lines) {
        if (clear_short) fputs("\033[H\033[2J", stdout);
        for (i = 0; i < lb->count; i++) {
            fputs(pager_buf_at(lb, i), stdout);
            putchar('\015');
        }
        fflush(stdout);
        return;
    }

    max_top = lb->count - page_lines;
    if (max_top < 0) max_top = 0;
    pager_draw_screen(lb, top, page_lines);

    for (;;) {
        enum pager_key k = pager_read_key(tty);
        int next = top;
        int half = (page_lines > 2) ? (page_lines / 2) : 1;

        if (k == PAGER_KEY_QUIT) {
            fputs("\033[1G\033[K", stdout);
            fflush(stdout);
            return;
        }
        if (k == PAGER_KEY_NONE) continue;
        if (k == PAGER_KEY_DOWN) next = top + 1;
        else if (k == PAGER_KEY_UP) next = top - 1;
        else if (k == PAGER_KEY_PGDN) next = top + page_lines;
        else if (k == PAGER_KEY_PGUP) next = top - page_lines;
        else if (k == PAGER_KEY_HALF_DN) next = top + half;
        else if (k == PAGER_KEY_HALF_UP) next = top - half;
        else if (k == PAGER_KEY_TOP) next = 0;
        else if (k == PAGER_KEY_BOTTOM) next = max_top;

        if (next < 0) next = 0;
        if (next > max_top) next = max_top;
        if (next == top) {
            if (k == PAGER_KEY_PGDN && top == max_top) {
                fputs("\033[1G\033[K", stdout);
                fflush(stdout);
                return;
            }
            continue;
        }
        top = next;
        pager_draw_screen(lb, top, page_lines);
    }
}

#endif
