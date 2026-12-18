//-------------------------------------------------------------------------------------------------
// File:        mdrender.h
//
// Description: Minimal Markdown to ANSI terminal renderer shared by md and man. Uses standard
//              16-color ANSI SGR (bold, dim, italic, underline, colors) compatible with macOS
//              Terminal, Windows Terminal, Linux, and tmux. Supports headings, inline styles,
//              fenced code blocks, lists, blockquotes, rules, aligned/wrapped Markdown tables,
//              optional man-page header/footer bars, left/right margins, and dynamic reflow
//              using live ANSI DSR width (on a TTY) or TERMCOLS / COLUMNS (fallback 80).
// Owner:       afoe
// Version:     0.13
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//-------------------------------------------------------------------------------------------------

#ifndef Q9_MDRENDER_H
#define Q9_MDRENDER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME
#include <modes.h>
#include <signal.h>
#endif

#define MD_RST      "\033[0m"
#define MD_BOLD     "\033[1m"
#define MD_DIM      "\033[2m"
#define MD_ITALIC   "\033[3m"
#define MD_UNDER    "\033[4m"
#define MD_H1       "\033[1;4;96m"
#define MD_H2       "\033[1;36m"
#define MD_H3       "\033[1;33m"
#define MD_CODE     "\033[93m"
#define MD_BLOCK    "\033[32m"
#define MD_QUOTE    "\033[2m"

#define MD_TBL_MAX_ROWS 32
#define MD_TBL_MAX_COLS 8
#define MD_CELL_MAX     160
#define MD_CELL_REND    256
#define MD_PARA_MAX     2048
#define MD_REND_MAX     3072
#define MD_MARGIN_STR   "  "
#define MD_MARGIN_W     2

struct md_header {
    const char *left;    // e.g. "MAN(1)" (NULL = no header/footer bar)
    const char *right;   // e.g. "Systemkommandos (Kapitel 1)"
    const char *footer;  // e.g. "Q9-OS"
    int skip_first_h1;   // 1 = omit leading "# ..." when header bar already shows title
};

struct md_out {
    FILE *fp;
    char *buf;
    size_t len;
    size_t cap;
};

static int md_out_grow(struct md_out *out, size_t extra)
{
    size_t newcap;
    char *grown;

    if (out->len + extra + 1 <= out->cap) return 1;
    newcap = out->cap ? (out->cap * 2) : 16384;
    while (newcap < out->len + extra + 1) newcap *= 2;
    grown = (char *)realloc(out->buf, newcap);
    if (!grown) return 0;
    out->buf = grown;
    out->cap = newcap;
    return 1;
}

static void md_putc(int ch, struct md_out *out)
{
    if (out->fp) {
        fputc(ch, out->fp);
        return;
    }
    if (!md_out_grow(out, 1)) return;
    out->buf[out->len++] = (char)ch;
    out->buf[out->len] = 0;
}

static void md_write(const char *s, size_t n, struct md_out *out)
{
    if (n == 0) return;
    if (out->fp) {
        fwrite(s, 1, n, out->fp);
        return;
    }
    if (!md_out_grow(out, n)) return;
    memcpy(out->buf + out->len, s, n);
    out->len += n;
    out->buf[out->len] = 0;
}

static void md_puts(const char *s, struct md_out *out)
{
    if (out->fp) {
        fputs(s, out->fp);
        return;
    }
    md_write(s, strlen(s), out);
}

#if defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME
static int md_tty_getch_timeout(path_id path, int max_ticks)
{
    int tries;

    for (tries = 0; tries < max_ticks; tries++) {
        u_int32 avail = 0;
        if (_os_gs_ready(path, &avail) == 0 && avail > 0) {
            unsigned char ch = 0;
            u_int32 count = 1;
            if (_os_read(path, &ch, &count) == 0 && count > 0) return (int)ch;
            return -1;
        }
        {
            u_int32 one = 1;
            _os_sleep(&one);
        }
    }
    return -1;
}

// Query live terminal width via ANSI DSR when stdout is a TTY.
static int md_query_tty_cols(FILE *out)
{
    const char *term;
    const char *dev;
    path_id path = 0;
    int ch;
    int cols = 0;

    if (!isatty(1)) return 0;
    term = getenv("TERM");
    dev = (term && *term == '/') ? term : "/term";
    if (_os_open(dev, FAM_READ, &path) != 0) {
        if (strcmp(dev, "/term") == 0 || _os_open("/term", FAM_READ, &path) != 0) return 0;
    }

    fputs("\0337\033[999;999H\033[6n\0338", out);
    fflush(out);
    ch = md_tty_getch_timeout(path, 25);
    if (ch == 27) {
        ch = md_tty_getch_timeout(path, 10);
        if (ch == '[') {
            while ((ch = md_tty_getch_timeout(path, 10)) >= '0' && ch <= '9') {
                // skip rows
            }
            if (ch == ';') {
                while ((ch = md_tty_getch_timeout(path, 10)) >= '0' && ch <= '9') {
                    cols = cols * 10 + (ch - '0');
                }
                if (ch != 'R') cols = 0;
            }
        }
    }
    _os_close(path);
    return (cols >= 20 && cols <= 400) ? cols : 0;
}
#endif

static int md_term_cols(FILE *out)
{
    const char *env;
    long v;

#if defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME
    {
        int live = md_query_tty_cols(out);
        if (live >= 20 && live <= 400) return live;
    }
#else
    (void)out;
#endif
    env = getenv("TERMCOLS");
    if (!env || !*env) env = getenv("COLUMNS");
    if (env && *env) {
        v = strtol(env, NULL, 10);
        if (v >= 20 && v <= 400) return (int)v;
    }
    return 80;
}

static void md_buf_append(char *dst, size_t *pos, size_t cap, const char *s, size_t len)
{
    if (*pos + 1 >= cap) return;
    if (len > cap - 1 - *pos) len = cap - 1 - *pos;
    memcpy(dst + *pos, s, len);
    *pos += len;
    dst[*pos] = 0;
}

static void md_buf_puts(char *dst, size_t *pos, size_t cap, const char *s)
{
    md_buf_append(dst, pos, cap, s, strlen(s));
}

static void md_buf_putc(char *dst, size_t *pos, size_t cap, char ch)
{
    if (*pos + 1 >= cap) return;
    dst[(*pos)++] = ch;
    dst[*pos] = 0;
}

// Render inline Markdown into a buffer with optional ANSI SGR escapes.
static void md_render_inline_buf(const char *s, char *dst, size_t cap, int ansi)
{
    size_t pos = 0;

    if (cap == 0) return;
    dst[0] = 0;
    while (*s != 0) {
        // Inline code: `...`
        if (*s == '`') {
            const char *end = strchr(s + 1, '`');
            if (end != NULL) {
                if (ansi) md_buf_puts(dst, &pos, cap, MD_CODE);
                s++;
                md_buf_append(dst, &pos, cap, s, (size_t)(end - s));
                if (ansi) md_buf_puts(dst, &pos, cap, MD_RST);
                s = end + 1;
                continue;
            }
        }
        // Bold: **...**
        if (s[0] == '*' && s[1] == '*') {
            const char *end = strstr(s + 2, "**");
            if (end != NULL && end > s + 2) {
                if (ansi) md_buf_puts(dst, &pos, cap, MD_BOLD);
                s += 2;
                md_buf_append(dst, &pos, cap, s, (size_t)(end - s));
                if (ansi) md_buf_puts(dst, &pos, cap, MD_RST);
                s = end + 2;
                continue;
            }
        }
        // Italic: *...* (not followed by space)
        if (s[0] == '*' && s[1] != 0 && s[1] != ' ' && s[1] != '*') {
            const char *end = strchr(s + 1, '*');
            if (end != NULL && end > s + 1 && end[-1] != ' ') {
                if (ansi) md_buf_puts(dst, &pos, cap, MD_ITALIC);
                s++;
                md_buf_append(dst, &pos, cap, s, (size_t)(end - s));
                if (ansi) md_buf_puts(dst, &pos, cap, MD_RST);
                s = end + 1;
                continue;
            }
        }
        // Link: [label](target)
        if (s[0] == '[') {
            const char *rb = strchr(s + 1, ']');
            if (rb != NULL && rb[1] == '(') {
                const char *rp = strchr(rb + 2, ')');
                if (rp != NULL) {
                    if (ansi) md_buf_puts(dst, &pos, cap, MD_UNDER);
                    md_buf_append(dst, &pos, cap, s + 1, (size_t)(rb - (s + 1)));
                    if (ansi) md_buf_puts(dst, &pos, cap, MD_RST);
                    s = rp + 1;
                    continue;
                }
            }
        }
        md_buf_putc(dst, &pos, cap, *s++);
    }
}

// Track active ANSI SGR sequence ("\033[...m") while emitting bytes.
static const char *md_emit_sgr(const char *p, struct md_out *out, char cur_sgr[16])
{
    const char *end = p + 2;
    size_t len;

    while (*end && *end != 'm' && (size_t)(end - p) < 15) end++;
    if (*end == 'm') {
        len = (size_t)(end - p + 1);
        md_write(p, len, out);
        if (len == 4 && memcmp(p, MD_RST, 4) == 0) {
            cur_sgr[0] = 0;
        } else if (len < 16) {
            memcpy(cur_sgr, p, len);
            cur_sgr[len] = 0;
        }
        return end + 1;
    }
    md_putc(*p, out);
    return p + 1;
}

// Measure next whitespace-delimited word in an ANSI-rendered string.
static const char *md_scan_word(const char *p, int *vis_w)
{
    int w = 0;

    while (*p && *p != ' ' && *p != '\t') {
        if (p[0] == '\033' && p[1] == '[') {
            const char *e = p + 2;
            while (*e && *e != 'm' && (size_t)(e - p) < 15) e++;
            if (*e == 'm') {
                p = e + 1;
                continue;
            }
        }
        if (((unsigned char)*p & 0xC0U) != 0x80U) w++;
        p++;
    }
    *vis_w = w;
    return p;
}

static void md_emit_span(const char *start, const char *end, struct md_out *out, char cur_sgr[16])
{
    const char *p = start;

    while (p < end) {
        if (p[0] == '\033' && p[1] == '[') {
            p = md_emit_sgr(p, out, cur_sgr);
            continue;
        }
        md_putc(*p++, out);
    }
}

// Word-wrap an already-rendered ANSI string to max_cols with optional prefixes.
static void md_wrap_emit(const char *rendered, int max_cols,
                         const char *first_pfx, int first_pfx_w,
                         const char *cont_pfx, int cont_pfx_w,
                         const char *base_sgr, struct md_out *out, int ansi)
{
    const char *p = rendered;
    char cur_sgr[16];
    int col;
    int line_has_word = 0;

    cur_sgr[0] = 0;
    if (first_pfx && *first_pfx) md_puts(first_pfx, out);
    if (ansi && base_sgr && *base_sgr) md_puts(base_sgr, out);
    col = first_pfx_w;

    while (*p) {
        int had_space = 0;
        const char *wstart;
        const char *wend;
        int wlen = 0;

        while (*p == ' ' || *p == '\t') {
            had_space = 1;
            p++;
        }
        if (!*p) break;

        wstart = p;
        wend = md_scan_word(p, &wlen);

        if (line_has_word && col + (had_space ? 1 : 0) + wlen > max_cols) {
            if (ansi && (cur_sgr[0] || (base_sgr && *base_sgr))) md_puts(MD_RST, out);
            md_putc('\015', out);
            if (cont_pfx && *cont_pfx) md_puts(cont_pfx, out);
            if (ansi && base_sgr && *base_sgr) md_puts(base_sgr, out);
            if (ansi && cur_sgr[0]) md_puts(cur_sgr, out);
            col = cont_pfx_w;
            line_has_word = 0;
        } else if (line_has_word && had_space) {
            md_putc(' ', out);
            col++;
        }

        md_emit_span(wstart, wend, out, cur_sgr);
        col += wlen;
        line_has_word = 1;
        p = wend;
    }

    if (ansi && (cur_sgr[0] || (base_sgr && *base_sgr))) md_puts(MD_RST, out);
    md_putc('\015', out);
}

// Emit one wrapped slice of an ANSI-rendered table cell up to max_w columns.
// Advances *pp to remaining text; returns number of visible columns emitted.
static int md_cell_emit_line(const char **pp, int max_w, struct md_out *out, char cur_sgr[16],
                             const char *base_sgr, int ansi)
{
    const char *p = *pp;
    int col = 0;
    int has_word = 0;

    while (*p == ' ' || *p == '\t') p++;
    if (!*p) {
        *pp = p;
        return 0;
    }
    if (ansi && base_sgr && *base_sgr) md_puts(base_sgr, out);
    if (ansi && cur_sgr[0]) md_puts(cur_sgr, out);

    while (*p) {
        int had_space = 0;
        const char *wstart;
        const char *wend;
        int wlen = 0;

        while (*p == ' ' || *p == '\t') {
            had_space = 1;
            p++;
        }
        if (!*p) break;

        wstart = p;
        wend = md_scan_word(p, &wlen);

        if (has_word && col + (had_space ? 1 : 0) + wlen > max_w) {
            p = wstart;
            break;
        }
        if (!has_word && wlen > max_w) {
            // Single word wider than column: hard-split at max_w visible chars.
            const char *q = wstart;
            int taken = 0;
            while (q < wend && taken < max_w) {
                if (q[0] == '\033' && q[1] == '[') {
                    q = md_emit_sgr(q, out, cur_sgr);
                    continue;
                }
                md_putc(*q++, out);
                while (q < wend && (((unsigned char)*q & 0xC0U) == 0x80U)) {
                    md_putc(*q++, out);
                }
                taken++;
            }
            col += taken;
            p = q;
            break;
        }
        if (has_word && had_space) {
            md_putc(' ', out);
            col++;
        }
        md_emit_span(wstart, wend, out, cur_sgr);
        col += wlen;
        has_word = 1;
        p = wend;
    }

    if (ansi && (cur_sgr[0] || (base_sgr && *base_sgr))) md_puts(MD_RST, out);
    while (*p == ' ' || *p == '\t') p++;
    *pp = p;
    return col;
}

// Visible terminal width of an inline Markdown string (UTF-8 aware, ignores syntax markers).
static int md_display_len(const char *s)
{
    int cols = 0;

    while (*s != 0) {
        if (*s == '`') {
            const char *end = strchr(s + 1, '`');
            if (end != NULL) {
                s++;
                while (s < end) {
                    if (((unsigned char)*s & 0xC0U) != 0x80U) cols++;
                    s++;
                }
                s = end + 1;
                continue;
            }
        }
        if (s[0] == '*' && s[1] == '*') {
            const char *end = strstr(s + 2, "**");
            if (end != NULL && end > s + 2) {
                s += 2;
                while (s < end) {
                    if (((unsigned char)*s & 0xC0U) != 0x80U) cols++;
                    s++;
                }
                s = end + 2;
                continue;
            }
        }
        if (s[0] == '*' && s[1] != 0 && s[1] != ' ' && s[1] != '*') {
            const char *end = strchr(s + 1, '*');
            if (end != NULL && end > s + 1 && end[-1] != ' ') {
                s++;
                while (s < end) {
                    if (((unsigned char)*s & 0xC0U) != 0x80U) cols++;
                    s++;
                }
                s = end + 1;
                continue;
            }
        }
        if (s[0] == '[') {
            const char *rb = strchr(s + 1, ']');
            if (rb != NULL && rb[1] == '(') {
                const char *rp = strchr(rb + 2, ')');
                if (rp != NULL) {
                    const char *p = s + 1;
                    while (p < rb) {
                        if (((unsigned char)*p & 0xC0U) != 0x80U) cols++;
                        p++;
                    }
                    s = rp + 1;
                    continue;
                }
            }
        }
        if (((unsigned char)*s & 0xC0U) != 0x80U) cols++;
        s++;
    }
    return cols;
}

static void md_emit_rule(int content_w, struct md_out *out, int ansi)
{
    int i;

    md_puts(MD_MARGIN_STR, out);
    if (ansi) md_puts(MD_DIM, out);
    for (i = 0; i < content_w; i++) md_putc('-', out);
    if (ansi) md_puts(MD_RST, out);
    md_putc('\015', out);
}

static void md_emit_bar(const char *left, const char *left_sgr,
                        const char *right, const char *right_sgr,
                        int content_w, struct md_out *out, int ansi)
{
    int lw = left ? md_display_len(left) : 0;
    int rw = right ? md_display_len(right) : 0;
    int gap = content_w - lw - rw;
    int i;

    if (gap < 2) gap = 2;
    md_puts(MD_MARGIN_STR, out);
    if (left && *left) {
        if (ansi && left_sgr) md_puts(left_sgr, out);
        md_puts(left, out);
        if (ansi && left_sgr) md_puts(MD_RST, out);
    }
    if (right && *right) {
        for (i = 0; i < gap; i++) md_putc(' ', out);
        if (ansi && right_sgr) md_puts(right_sgr, out);
        md_puts(right, out);
        if (ansi && right_sgr) md_puts(MD_RST, out);
    }
    md_putc('\015', out);
}

static int md_is_rule(const char *s)
{
    int count = 0;
    char ch = *s;

    if (ch != '-' && ch != '*' && ch != '_') return 0;
    while (*s != 0) {
        if (*s == ch) count++;
        else if (*s != ' ') return 0;
        s++;
    }
    return count >= 3;
}

static int md_is_table_line(const char *p)
{
    return p[0] == '|' && strchr(p + 1, '|') != NULL;
}

static int md_is_table_sep(const char *p)
{
    int dashes = 0;

    while (*p != 0) {
        if (*p == '-') dashes++;
        else if (*p != '|' && *p != ':' && *p != ' ' && *p != '\t') return 0;
        p++;
    }
    return dashes >= 2;
}

#define MD_CELL(t, r, c) ((t)->cells + (((r) * MD_TBL_MAX_COLS + (c)) * MD_CELL_MAX))
#define MD_CELL_BUF(ctx, c) ((ctx)->cell_buf + ((c) * MD_CELL_REND))

struct md_table {
    char cells[MD_TBL_MAX_ROWS * MD_TBL_MAX_COLS * MD_CELL_MAX];
    int is_sep[MD_TBL_MAX_ROWS];
    int row_cols[MD_TBL_MAX_ROWS];
    int col_w[MD_TBL_MAX_COLS];
    int nrows;
    int ncols;
};

struct md_ctx {
    struct md_table tbl;
    char para[MD_PARA_MAX];
    size_t para_len;
    char rendered[MD_REND_MAX];
    char cell_buf[MD_TBL_MAX_COLS * MD_CELL_REND];
};

static void md_table_add_row(struct md_table *tbl, const char *p)
{
    int r = tbl->nrows;
    int c = 0;

    if (r >= MD_TBL_MAX_ROWS) return;
    if (md_is_table_sep(p)) {
        tbl->is_sep[r] = 1;
        tbl->row_cols[r] = 0;
        tbl->nrows++;
        return;
    }
    tbl->is_sep[r] = 0;
    if (*p == '|') p++;
    while (*p != 0 && c < MD_TBL_MAX_COLS) {
        const char *end = strchr(p, '|');
        const char *s = p;
        const char *e = end ? end : (p + strlen(p));
        size_t len;
        int w;

        // Ignore trailing empty cell after the closing '|'
        if (end == NULL) {
            while (s < e && (*s == ' ' || *s == '\t')) s++;
            if (s == e) break;
        }
        while (s < e && (*s == ' ' || *s == '\t')) s++;
        while (e > s && (e[-1] == ' ' || e[-1] == '\t')) e--;
        len = (size_t)(e - s);
        if (len >= MD_CELL_MAX) len = MD_CELL_MAX - 1;
        {
            char *dst = MD_CELL(tbl, r, c);
            memcpy(dst, s, len);
            dst[len] = 0;
            w = md_display_len(dst);
        }
        if (w > tbl->col_w[c]) tbl->col_w[c] = w;
        c++;
        if (end == NULL) break;
        p = end + 1;
    }
    tbl->row_cols[r] = c;
    if (c > tbl->ncols) tbl->ncols = c;
    tbl->nrows++;
}

static void md_table_fit(struct md_table *tbl, int max_cols)
{
    int c;
    int total;

    if (tbl->ncols <= 0) return;
    for (;;) {
        int widest = -1;
        total = (MD_MARGIN_W + 2) + (tbl->ncols - 1) * 3;
        for (c = 0; c < tbl->ncols; c++) {
            total += tbl->col_w[c];
            if (tbl->col_w[c] > 8 && (widest < 0 || tbl->col_w[c] > tbl->col_w[widest])) {
                widest = c;
            }
        }
        if (total <= max_cols || widest < 0) break;
        tbl->col_w[widest]--;
    }
}

static void md_table_flush(struct md_ctx *ctx, int max_cols, struct md_out *out, int ansi)
{
    struct md_table *tbl = &ctx->tbl;
    int r;
    int c;
    int k;
    int has_header = (tbl->nrows >= 2 && tbl->is_sep[1]);

    if (tbl->nrows == 0) return;
    md_table_fit(tbl, max_cols);

    for (r = 0; r < tbl->nrows; r++) {
        const char *pos[MD_TBL_MAX_COLS];
        char cur_sgr[MD_TBL_MAX_COLS][16];
        int is_hdr = (has_header && r == 0);
        int any_left;

        if (tbl->is_sep[r]) {
            md_puts(MD_MARGIN_STR "  ", out);
            if (ansi) md_puts(MD_DIM, out);
            for (c = 0; c < tbl->ncols; c++) {
                if (c > 0) md_puts("-+-", out);
                for (k = 0; k < tbl->col_w[c]; k++) md_putc('-', out);
            }
            if (ansi) md_puts(MD_RST, out);
            md_putc('\015', out);
            continue;
        }

        for (c = 0; c < tbl->ncols; c++) {
            const char *cell = (c < tbl->row_cols[r]) ? MD_CELL(tbl, r, c) : "";
            md_render_inline_buf(cell, MD_CELL_BUF(ctx, c), MD_CELL_REND, is_hdr ? 0 : ansi);
            pos[c] = MD_CELL_BUF(ctx, c);
            cur_sgr[c][0] = 0;
        }

        do {
            any_left = 0;
            md_puts(MD_MARGIN_STR "  ", out);
            for (c = 0; c < tbl->ncols; c++) {
                int w;
                int pad;

                if (c > 0) {
                    if (ansi) md_puts(MD_DIM, out);
                    md_puts(" | ", out);
                    if (ansi) md_puts(MD_RST, out);
                }
                w = md_cell_emit_line(&pos[c], tbl->col_w[c], out, cur_sgr[c],
                                      (is_hdr && ansi) ? MD_BOLD : NULL, ansi);
                pad = tbl->col_w[c] - w;
                if (c + 1 < tbl->ncols) {
                    for (k = 0; k < pad; k++) md_putc(' ', out);
                }
                if (*pos[c] != 0) any_left = 1;
            }
            md_putc('\015', out);
        } while (any_left);
    }

    tbl->nrows = 0;
    tbl->ncols = 0;
    for (c = 0; c < MD_TBL_MAX_COLS; c++) tbl->col_w[c] = 0;
}

static void md_para_flush(struct md_ctx *ctx, int max_cols, struct md_out *out, int ansi)
{
    if (ctx->para_len == 0) return;
    md_render_inline_buf(ctx->para, ctx->rendered, MD_REND_MAX, ansi);
    md_wrap_emit(ctx->rendered, max_cols, MD_MARGIN_STR, MD_MARGIN_W,
                 MD_MARGIN_STR, MD_MARGIN_W, NULL, out, ansi);
    ctx->para_len = 0;
    ctx->para[0] = 0;
}

static void md_render_core(FILE *in, struct md_out *out, int ansi,
                           const struct md_header *hdr, int term_cols)
{
    char line[512];
    int in_code = 0;
    int content_w = (term_cols > MD_MARGIN_W * 2 + 12) ? (term_cols - MD_MARGIN_W * 2) : (term_cols - 1);
    int max_cols = MD_MARGIN_W + content_w;
    int skip_h1 = (hdr && hdr->skip_first_h1) ? 1 : 0;
    int skip_blank_after_h1 = 0;
    struct md_ctx *ctx = (struct md_ctx *)malloc(sizeof(*ctx));

    if (!ctx) return;
    memset(ctx, 0, sizeof(*ctx));

    if (hdr && hdr->left) {
        md_putc('\015', out);
        md_emit_bar(hdr->left, MD_H1, hdr->right, MD_H2, content_w, out, ansi);
        md_emit_rule(content_w, out, ansi);
        md_putc('\015', out);
    }

    while (fgets(line, sizeof line, in) != NULL) {
        size_t n = strlen(line);
        const char *p;

        while (n > 0 && (line[n - 1] == '\012' || line[n - 1] == '\015')) {
            line[--n] = 0;
        }
        p = line;
        while (*p == ' ' || *p == '\t') p++;

        // Fenced code block: ```
        if (p[0] == '`' && p[1] == '`' && p[2] == '`') {
            skip_h1 = 0;
            skip_blank_after_h1 = 0;
            md_para_flush(ctx, max_cols, out, ansi);
            md_table_flush(ctx, max_cols, out, ansi);
            in_code = !in_code;
            continue;
        }
        if (in_code) {
            md_puts(MD_MARGIN_STR "  ", out);
            if (ansi) md_puts(MD_BLOCK, out);
            md_puts(line, out);
            if (ansi) md_puts(MD_RST, out);
            md_putc('\015', out);
            continue;
        }

        // Markdown pipe table: | col1 | col2 |
        if (md_is_table_line(p)) {
            skip_h1 = 0;
            skip_blank_after_h1 = 0;
            md_para_flush(ctx, max_cols, out, ansi);
            if (ctx->tbl.nrows >= MD_TBL_MAX_ROWS) {
                md_table_flush(ctx, max_cols, out, ansi);
            }
            md_table_add_row(&ctx->tbl, p);
            continue;
        } else if (ctx->tbl.nrows > 0) {
            md_table_flush(ctx, max_cols, out, ansi);
        }

        // Blank line
        if (*p == 0) {
            if (skip_blank_after_h1) {
                skip_blank_after_h1 = 0;
                continue;
            }
            md_para_flush(ctx, max_cols, out, ansi);
            md_putc('\015', out);
            continue;
        }

        // Horizontal rule
        if (md_is_rule(p)) {
            skip_h1 = 0;
            skip_blank_after_h1 = 0;
            md_para_flush(ctx, max_cols, out, ansi);
            md_emit_rule(content_w, out, ansi);
            continue;
        }

        // Headings: #, ##, ###
        if (p[0] == '#') {
            int level = 0;
            while (p[level] == '#' && level < 6) level++;
            if (p[level] == ' ' || p[level] == '\t') {
                const char *hsgr = (level == 1) ? MD_H1 : (level == 2 ? MD_H2 : MD_H3);
                if (skip_h1 && level == 1) {
                    skip_h1 = 0;
                    skip_blank_after_h1 = 1;
                    continue;
                }
                skip_h1 = 0;
                skip_blank_after_h1 = 0;
                md_para_flush(ctx, max_cols, out, ansi);
                p += level;
                while (*p == ' ' || *p == '\t') p++;
                md_wrap_emit(p, max_cols, MD_MARGIN_STR, MD_MARGIN_W,
                             MD_MARGIN_STR, MD_MARGIN_W, hsgr, out, ansi);
                continue;
            }
        }

        skip_h1 = 0;
        skip_blank_after_h1 = 0;

        // Blockquote: > ...
        if (p[0] == '>' && (p[1] == ' ' || p[1] == 0)) {
            md_para_flush(ctx, max_cols, out, ansi);
            p += (p[1] == ' ') ? 2 : 1;
            md_render_inline_buf(p, ctx->rendered, MD_REND_MAX, ansi);
            md_wrap_emit(ctx->rendered, max_cols,
                         ansi ? (MD_MARGIN_STR MD_QUOTE "  | ") : (MD_MARGIN_STR "  | "),
                         MD_MARGIN_W + 4,
                         ansi ? (MD_MARGIN_STR MD_QUOTE "  | ") : (MD_MARGIN_STR "  | "),
                         MD_MARGIN_W + 4,
                         ansi ? MD_QUOTE : NULL, out, ansi);
            continue;
        }

        // Unordered list item: - ... or * ...
        if ((p[0] == '-' || p[0] == '*') && p[1] == ' ') {
            size_t indent = (size_t)(p - line);
            char fpfx[64];
            char cpfx[64];
            size_t fi = 0;
            size_t ci = 0;
            size_t i;

            md_para_flush(ctx, max_cols, out, ansi);
            if (indent > 28) indent = 28;
            md_buf_puts(fpfx, &fi, sizeof fpfx, MD_MARGIN_STR);
            md_buf_puts(cpfx, &ci, sizeof cpfx, MD_MARGIN_STR);
            for (i = 0; i < indent; i++) {
                md_buf_putc(fpfx, &fi, sizeof fpfx, ' ');
                md_buf_putc(cpfx, &ci, sizeof cpfx, ' ');
            }
            if (ansi) md_buf_puts(fpfx, &fi, sizeof fpfx, MD_BOLD);
            md_buf_puts(fpfx, &fi, sizeof fpfx, "  * ");
            if (ansi) md_buf_puts(fpfx, &fi, sizeof fpfx, MD_RST);
            md_buf_puts(cpfx, &ci, sizeof cpfx, "    ");

            md_render_inline_buf(p + 2, ctx->rendered, MD_REND_MAX, ansi);
            md_wrap_emit(ctx->rendered, max_cols, fpfx, MD_MARGIN_W + (int)indent + 4,
                         cpfx, MD_MARGIN_W + (int)indent + 4, NULL, out, ansi);
            continue;
        }

        // Explicitly indented plain-text line: flush paragraph and preserve indent
        if (line[0] == ' ' || line[0] == '\t') {
            size_t indent = (size_t)(p - line);
            char pfx[48];
            size_t pi = 0;
            size_t i;

            md_para_flush(ctx, max_cols, out, ansi);
            if (indent > 28) indent = 28;
            md_buf_puts(pfx, &pi, sizeof pfx, MD_MARGIN_STR);
            for (i = 0; i < indent; i++) md_buf_putc(pfx, &pi, sizeof pfx, ' ');
            md_render_inline_buf(p, ctx->rendered, MD_REND_MAX, ansi);
            md_wrap_emit(ctx->rendered, max_cols, pfx, MD_MARGIN_W + (int)indent,
                         pfx, MD_MARGIN_W + (int)indent, NULL, out, ansi);
            continue;
        }

        // Normal paragraph line: reflow consecutive lines to fill terminal width
        if (ctx->para_len > 0 && ctx->para_len + 1 + strlen(p) >= MD_PARA_MAX) {
            md_para_flush(ctx, max_cols, out, ansi);
        }
        if (ctx->para_len > 0) {
            ctx->para[ctx->para_len++] = ' ';
        }
        {
            size_t plen = strlen(p);
            if (ctx->para_len + plen >= MD_PARA_MAX) {
                plen = MD_PARA_MAX - 1 - ctx->para_len;
            }
            memcpy(ctx->para + ctx->para_len, p, plen);
            ctx->para_len += plen;
            ctx->para[ctx->para_len] = 0;
        }
    }

    md_para_flush(ctx, max_cols, out, ansi);
    md_table_flush(ctx, max_cols, out, ansi);

    if (hdr && hdr->left) {
        md_putc('\015', out);
        md_emit_rule(content_w, out, ansi);
        md_emit_bar(hdr->footer ? hdr->footer : "Q9-OS", MD_DIM,
                    hdr->left, MD_DIM, content_w, out, ansi);
        md_putc('\015', out);
    }

    free((char *)ctx);
}

static void md_render_file_ex(FILE *in, FILE *out, int ansi, const struct md_header *hdr)
{
    struct md_out sink;
    memset(&sink, 0, sizeof(sink));
    sink.fp = out;
    md_render_core(in, &sink, ansi, hdr, md_term_cols(out));
}

static int md_render_file_buf(FILE *in, int ansi, const struct md_header *hdr,
                              int term_cols, char **out_buf, size_t *out_len)
{
    struct md_out sink;
    memset(&sink, 0, sizeof(sink));
    if (term_cols < 20 || term_cols > 400) term_cols = 80;
    md_render_core(in, &sink, ansi, hdr, term_cols);
    *out_buf = sink.buf;
    *out_len = sink.len;
    return sink.buf != NULL;
}

#define md_render_file(in, out, ansi) md_render_file_ex((in), (out), (ansi), NULL)

#endif
