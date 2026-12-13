//-------------------------------------------------------------------------------------------------
// File:        mdrender.h
//
// Description: Minimal Markdown to ANSI terminal renderer shared by md and man. Uses standard
//              16-color ANSI SGR (bold, dim, italic, underline, colors) compatible with macOS
//              Terminal, Windows Terminal, Linux, and tmux. Supports headings, inline styles,
//              fenced code blocks, lists, blockquotes, rules, and aligned Markdown tables.
// Owner:       afoe
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//-------------------------------------------------------------------------------------------------

#ifndef Q9_MDRENDER_H
#define Q9_MDRENDER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
#define MD_CELL_MAX     112

static void md_puts(const char *s, FILE *out)
{
    fputs(s, out);
}

static void md_render_inline(const char *s, FILE *out, int ansi)
{
    while (*s != 0) {
        // Inline code: `...`
        if (*s == '`') {
            const char *end = strchr(s + 1, '`');
            if (end != NULL) {
                if (ansi) md_puts(MD_CODE, out);
                s++;
                while (s < end) fputc(*s++, out);
                if (ansi) md_puts(MD_RST, out);
                s = end + 1;
                continue;
            }
        }
        // Bold: **...**
        if (s[0] == '*' && s[1] == '*') {
            const char *end = strstr(s + 2, "**");
            if (end != NULL && end > s + 2) {
                if (ansi) md_puts(MD_BOLD, out);
                s += 2;
                while (s < end) fputc(*s++, out);
                if (ansi) md_puts(MD_RST, out);
                s = end + 2;
                continue;
            }
        }
        // Italic: *...* (not followed by space)
        if (s[0] == '*' && s[1] != 0 && s[1] != ' ' && s[1] != '*') {
            const char *end = strchr(s + 1, '*');
            if (end != NULL && end > s + 1 && end[-1] != ' ') {
                if (ansi) md_puts(MD_ITALIC, out);
                s++;
                while (s < end) fputc(*s++, out);
                if (ansi) md_puts(MD_RST, out);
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
                    const char *p = s + 1;
                    if (ansi) md_puts(MD_UNDER, out);
                    while (p < rb) fputc(*p++, out);
                    if (ansi) md_puts(MD_RST, out);
                    s = rp + 1;
                    continue;
                }
            }
        }
        fputc(*s++, out);
    }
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

struct md_table {
    char cells[MD_TBL_MAX_ROWS][MD_TBL_MAX_COLS][MD_CELL_MAX];
    int is_sep[MD_TBL_MAX_ROWS];
    int row_cols[MD_TBL_MAX_ROWS];
    int col_w[MD_TBL_MAX_COLS];
    int nrows;
    int ncols;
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
        memcpy(tbl->cells[r][c], s, len);
        tbl->cells[r][c][len] = 0;
        w = md_display_len(tbl->cells[r][c]);
        if (w > tbl->col_w[c]) tbl->col_w[c] = w;
        c++;
        if (end == NULL) break;
        p = end + 1;
    }
    tbl->row_cols[r] = c;
    if (c > tbl->ncols) tbl->ncols = c;
    tbl->nrows++;
}

static void md_table_flush(struct md_table *tbl, FILE *out, int ansi)
{
    int r;
    int c;
    int k;
    int has_header = (tbl->nrows >= 2 && tbl->is_sep[1]);

    for (r = 0; r < tbl->nrows; r++) {
        if (tbl->is_sep[r]) {
            md_puts("  ", out);
            if (ansi) md_puts(MD_DIM, out);
            for (c = 0; c < tbl->ncols; c++) {
                if (c > 0) md_puts("-+-", out);
                for (k = 0; k < tbl->col_w[c]; k++) fputc('-', out);
            }
            if (ansi) md_puts(MD_RST, out);
            fputc('\015', out);
            continue;
        }
        md_puts("  ", out);
        for (c = 0; c < tbl->ncols; c++) {
            const char *cell = (c < tbl->row_cols[r]) ? tbl->cells[r][c] : "";
            int pad = tbl->col_w[c] - md_display_len(cell);
            if (c > 0) {
                if (ansi) md_puts(MD_DIM, out);
                md_puts(" | ", out);
                if (ansi) md_puts(MD_RST, out);
            }
            if (has_header && r == 0 && ansi) {
                md_puts(MD_BOLD, out);
                md_render_inline(cell, out, 0);
                md_puts(MD_RST, out);
            } else {
                md_render_inline(cell, out, ansi);
            }
            if (c + 1 < tbl->ncols) {
                for (k = 0; k < pad; k++) fputc(' ', out);
            }
        }
        fputc('\015', out);
    }
    tbl->nrows = 0;
    tbl->ncols = 0;
    for (c = 0; c < MD_TBL_MAX_COLS; c++) tbl->col_w[c] = 0;
}

static void md_render_file(FILE *in, FILE *out, int ansi)
{
    char line[512];
    int in_code = 0;
    struct md_table *tbl = NULL;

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
            if (tbl && tbl->nrows > 0) md_table_flush(tbl, out, ansi);
            in_code = !in_code;
            continue;
        }
        if (in_code) {
            md_puts("    ", out);
            if (ansi) md_puts(MD_BLOCK, out);
            md_puts(line, out);
            if (ansi) md_puts(MD_RST, out);
            fputc('\015', out);
            continue;
        }

        // Markdown pipe table: | col1 | col2 |
        if (md_is_table_line(p)) {
            if (!tbl) {
                tbl = (struct md_table *)malloc(sizeof(*tbl));
                if (tbl) memset(tbl, 0, sizeof(*tbl));
            }
            if (tbl) {
                if (tbl->nrows >= MD_TBL_MAX_ROWS) md_table_flush(tbl, out, ansi);
                md_table_add_row(tbl, p);
                continue;
            }
        } else if (tbl && tbl->nrows > 0) {
            md_table_flush(tbl, out, ansi);
        }

        // Blank line
        if (*p == 0) {
            fputc('\015', out);
            continue;
        }

        // Horizontal rule
        if (md_is_rule(p)) {
            if (ansi) md_puts(MD_DIM, out);
            md_puts("------------------------------------------------------------", out);
            if (ansi) md_puts(MD_RST, out);
            fputc('\015', out);
            continue;
        }

        // Headings: #, ##, ###
        if (p[0] == '#') {
            int level = 0;
            while (p[level] == '#' && level < 6) level++;
            if (p[level] == ' ' || p[level] == '\t') {
                p += level;
                while (*p == ' ' || *p == '\t') p++;
                if (ansi) {
                    md_puts(level == 1 ? MD_H1 : (level == 2 ? MD_H2 : MD_H3), out);
                }
                md_puts(p, out);
                if (ansi) md_puts(MD_RST, out);
                fputc('\015', out);
                continue;
            }
        }

        // Blockquote: > ...
        if (p[0] == '>' && (p[1] == ' ' || p[1] == 0)) {
            p += (p[1] == ' ') ? 2 : 1;
            if (ansi) md_puts(MD_QUOTE, out);
            md_puts("  | ", out);
            md_render_inline(p, out, ansi);
            if (ansi) md_puts(MD_RST, out);
            fputc('\015', out);
            continue;
        }

        // Unordered list item: - ... or * ...
        if ((p[0] == '-' || p[0] == '*') && p[1] == ' ') {
            size_t indent = (size_t)(p - line);
            size_t i;
            for (i = 0; i < indent; i++) fputc(' ', out);
            if (ansi) md_puts(MD_BOLD, out);
            md_puts("  * ", out);
            if (ansi) md_puts(MD_RST, out);
            md_render_inline(p + 2, out, ansi);
            fputc('\015', out);
            continue;
        }

        // Normal text line
        md_render_inline(line, out, ansi);
        fputc('\015', out);
    }
    if (tbl) {
        if (tbl->nrows > 0) md_table_flush(tbl, out, ansi);
        free(tbl);
    }
}

#endif
