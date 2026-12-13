//-------------------------------------------------------------------------------------------------
// File:        mdrender.h
//
// Description: Minimal Markdown to ANSI terminal renderer shared by md and man. Uses standard
//              16-color ANSI SGR (bold, dim, italic, underline, colors) compatible with macOS
//              Terminal, Windows Terminal, Linux, and tmux.
// Owner:       afoe
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//-------------------------------------------------------------------------------------------------

#ifndef Q9_MDRENDER_H
#define Q9_MDRENDER_H

#include <stdio.h>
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

static void md_render_file(FILE *in, FILE *out, int ansi)
{
    char line[512];
    int in_code = 0;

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
}

#endif
