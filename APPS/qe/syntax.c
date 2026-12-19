#include "syntax.h"
#include <string.h>

static int is_alpha(unsigned char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
static int is_digit(unsigned char c)
{
    return c >= '0' && c <= '9';
}
static int is_alnum(unsigned char c)
{
    return is_alpha(c) || is_digit(c);
}
static int is_hex(unsigned char c)
{
    return is_digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}
static char to_lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
}
static int word_eq(const char *s, size_t len, const char *w)
{
    size_t i = 0;
    while (i < len && w[i]) {
        if (s[i] != w[i]) return 0;
        i++;
    }
    return i == len && w[i] == 0;
}
static int word_ieq(const char *s, size_t len, const char *w)
{
    size_t i = 0;
    while (i < len && w[i]) {
        if (to_lower(s[i]) != w[i]) return 0;
        i++;
    }
    return i == len && w[i] == 0;
}
static int has_ext(const char *name, const char *ext)
{
    size_t nl = strlen(name), el = strlen(ext);
    if (nl <= el) return 0;
    return word_ieq(name + nl - el, el, ext);
}
int syntax_detect(const char *filename)
{
    size_t len;
    if (!filename) return SYN_OFF;
    if (has_ext(filename, ".c") || has_ext(filename, ".h")) return SYN_C;
    if (has_ext(filename, ".a") || has_ext(filename, ".s") ||
        has_ext(filename, ".asm") || has_ext(filename, ".s68") ||
        has_ext(filename, ".s68k")) return SYN_ASM;
    if (has_ext(filename, ".md")) return SYN_MD;
    len = strlen(filename);
    if (len > 2 && filename[len - 2] == '.' &&
        filename[len - 1] >= '1' && filename[len - 1] <= '9') return SYN_MD;
    return SYN_OFF;
}
const char *syntax_name(int mode)
{
    switch (mode) {
    case SYN_C:   return "C";
    case SYN_ASM: return "68k ASM";
    case SYN_MD:  return "Markdown";
    default:      return "OFF";
    }
}
static int in_word_list(const char *s, size_t n, const char *list, int ci)
{
    const char *p = list;
    while (*p) {
        const char *q = p;
        size_t wl;
        while (*q && *q != '|') q++;
        wl = (size_t)(q - p);
        if (wl == n) {
            size_t i = 0;
            while (i < n && (ci ? (to_lower(s[i]) == p[i]) : (s[i] == p[i]))) i++;
            if (i == n) return 1;
        }
        p = *q ? q + 1 : q;
    }
    return 0;
}
static int is_c_keyword(const char *s, size_t n)
{
    return in_word_list(s, n,
        "if|else|for|while|do|switch|case|default|break|continue|return|goto|"
        "sizeof|struct|union|enum|typedef|static|extern|const|volatile|register|auto", 0);
}
static int is_c_type(const char *s, size_t n)
{
    return in_word_list(s, n,
        "void|char|short|int|long|unsigned|signed|float|double|size_t|FILE|NULL|"
        "uint8_t|uint16_t|uint32_t|int32_t|u_int32|path_id|error_code", 0);
}
static int is_asm_reg(const char *s, size_t n)
{
    if (n == 2) {
        char c0 = to_lower(s[0]), c1 = to_lower(s[1]);
        if ((c0 == 'd' || c0 == 'a') && c1 >= '0' && c1 <= '7') return 1;
        if ((c0 == 's' && c1 == 'p') || (c0 == 'p' && c1 == 'c') || (c0 == 's' && c1 == 'r')) return 1;
    }
    return in_word_list(s, n, "ccr|usp|ssp", 1);
}
static int is_asm_dir(const char *s, size_t n)
{
    return in_word_list(s, n,
        "psect|vsect|ends|endsect|equ|set|org|dc|ds|dcb|include|use|opt|ttl|nam|ifp1|endc", 1);
}
static int is_asm_op(const char *s, size_t n)
{
    return in_word_list(s, n,
        "move|movea|moveq|movem|lea|pea|clr|tst|cmp|cmpa|cmpi|add|adda|addi|addq|"
        "sub|suba|subi|subq|muls|mulu|divs|divu|and|andi|or|ori|eor|not|neg|"
        "lsl|lsr|asl|asr|rol|ror|btst|bset|bclr|bra|bsr|jmp|jsr|rts|rte|rtr|"
        "beq|bne|blt|ble|bgt|bge|bcs|bcc|bmi|bpl|bls|bhi|dbra|dbf|link|unlk|"
        "trap|nop|ext|swap|exg|seq|sne", 1);
}
int syntax_scan_comment(int mode, const char *data, size_t len, int in_comment)
{
    size_t i = 0;
    if (mode != SYN_C) return 0;
    while (i < len) {
        if (in_comment) {
            if (data[i] == '*' && i + 1 < len && data[i + 1] == '/') { in_comment = 0; i += 2; }
            else i++;
        } else if (data[i] == '"' || data[i] == '\'') {
            char q = data[i++];
            while (i < len && data[i] != q) { if (data[i] == '\\' && i + 1 < len) i++; i++; }
            if (i < len) i++;
        } else if (data[i] == '/' && i + 1 < len && data[i + 1] == '/') {
            break;
        } else if (data[i] == '/' && i + 1 < len && data[i + 1] == '*') {
            in_comment = 1; i += 2;
        } else {
            i++;
        }
    }
    return in_comment;
}
static void fill_tok(unsigned char *toks, size_t max_toks, size_t a, size_t b, unsigned char t)
{
    size_t i;
    if (b > max_toks) b = max_toks;
    for (i = a; i < b; i++) toks[i] = t;
}
int syntax_highlight_line(int mode, const char *data, size_t len,
                          unsigned char *toks, size_t max_toks, int in_comment)
{
    size_t i = 0, limit = len < max_toks ? len : max_toks;
    memset((char *)toks, TOK_TEXT, limit);
    if (mode == SYN_OFF || !len) return 0;
    if (mode == SYN_C) {
        size_t first = 0;
        while (first < len && (data[first] == ' ' || data[first] == '\t')) first++;
        if (!in_comment && first < len && data[first] == '#') {
            fill_tok(toks, max_toks, first, len, TOK_PREPROC);
            return 0;
        }
        while (i < len) {
            if (in_comment) {
                size_t s = i;
                while (i < len && !(data[i] == '*' && i + 1 < len && data[i + 1] == '/')) i++;
                if (i < len) { i += 2; in_comment = 0; }
                fill_tok(toks, max_toks, s, i, TOK_COMMENT);
            } else if (data[i] == '/' && i + 1 < len && data[i + 1] == '/') {
                fill_tok(toks, max_toks, i, len, TOK_COMMENT);
                break;
            } else if (data[i] == '/' && i + 1 < len && data[i + 1] == '*') {
                size_t s = i;
                i += 2;
                in_comment = 1;
                while (i < len && !(data[i] == '*' && i + 1 < len && data[i + 1] == '/')) i++;
                if (i < len) { i += 2; in_comment = 0; }
                fill_tok(toks, max_toks, s, i, TOK_COMMENT);
            } else if (data[i] == '"' || data[i] == '\'') {
                size_t s = i;
                char q = data[i++];
                while (i < len && data[i] != q) { if (data[i] == '\\' && i + 1 < len) i++; i++; }
                if (i < len) i++;
                fill_tok(toks, max_toks, s, i, TOK_STRING);
            } else if (is_digit((unsigned char)data[i])) {
                size_t s = i;
                if (data[i] == '0' && i + 1 < len && (data[i + 1] == 'x' || data[i + 1] == 'X')) {
                    i += 2;
                    while (i < len && is_hex((unsigned char)data[i])) i++;
                } else {
                    while (i < len && is_digit((unsigned char)data[i])) i++;
                }
                while (i < len && (data[i] == 'u' || data[i] == 'U' || data[i] == 'l' || data[i] == 'L')) i++;
                fill_tok(toks, max_toks, s, i, TOK_NUMBER);
            } else if (is_alpha((unsigned char)data[i])) {
                size_t s = i;
                while (i < len && is_alnum((unsigned char)data[i])) i++;
                if (is_c_keyword(data + s, i - s)) fill_tok(toks, max_toks, s, i, TOK_KEYWORD);
                else if (is_c_type(data + s, i - s)) fill_tok(toks, max_toks, s, i, TOK_TYPE);
            } else {
                i++;
            }
        }
        return in_comment;
    }
    if (mode == SYN_ASM) {
        if (data[0] == '*') {
            fill_tok(toks, max_toks, 0, len, TOK_COMMENT);
            return 0;
        }
        while (i < len) {
            if (data[i] == ';') {
                fill_tok(toks, max_toks, i, len, TOK_COMMENT);
                break;
            } else if (data[i] == '"' || data[i] == '\'') {
                size_t s = i;
                char q = data[i++];
                while (i < len && data[i] != q) i++;
                if (i < len) i++;
                fill_tok(toks, max_toks, s, i, TOK_STRING);
            } else if (data[i] == '$' || (data[i] == '#' && i + 1 < len) || is_digit((unsigned char)data[i])) {
                size_t s = i;
                if (data[i] == '#') i++;
                if (i < len && data[i] == '$') { i++; while (i < len && is_hex((unsigned char)data[i])) i++; }
                else if (i < len && data[i] == '%') { i++; while (i < len && (data[i] == '0' || data[i] == '1')) i++; }
                else { while (i < len && is_digit((unsigned char)data[i])) i++; }
                fill_tok(toks, max_toks, s, i, TOK_NUMBER);
            } else if (is_alpha((unsigned char)data[i])) {
                size_t s = i, base_end;
                while (i < len && is_alnum((unsigned char)data[i])) i++;
                base_end = i;
                if (i + 1 < len && data[i] == '.' && is_alpha((unsigned char)data[i + 1])) i += 2;
                if (is_asm_dir(data + s, base_end - s)) fill_tok(toks, max_toks, s, i, TOK_PREPROC);
                else if (is_asm_op(data + s, base_end - s)) fill_tok(toks, max_toks, s, i, TOK_KEYWORD);
                else if (base_end == i && is_asm_reg(data + s, i - s)) fill_tok(toks, max_toks, s, i, TOK_TYPE);
            } else {
                i++;
            }
        }
        return 0;
    }
    if (mode == SYN_MD) {
        size_t first = 0;
        while (first < len && (data[first] == ' ' || data[first] == '\t')) first++;
        if (first < len && data[first] == '#') {
            fill_tok(toks, max_toks, first, len, TOK_KEYWORD);
            return 0;
        }
        if (first < len && data[first] == '>') {
            fill_tok(toks, max_toks, first, len, TOK_COMMENT);
            return 0;
        }
        if (first + 2 < len && data[first] == '`' && data[first + 1] == '`' && data[first + 2] == '`') {
            fill_tok(toks, max_toks, first, len, TOK_PREPROC);
            return 0;
        }
        while (i < len) {
            if (data[i] == '`') {
                size_t s = i++;
                while (i < len && data[i] != '`') i++;
                if (i < len) i++;
                fill_tok(toks, max_toks, s, i, TOK_STRING);
            } else if (data[i] == '*' && i + 1 < len && data[i + 1] == '*') {
                size_t s = i;
                i += 2;
                while (i + 1 < len && !(data[i] == '*' && data[i + 1] == '*')) i++;
                if (i + 1 < len) i += 2;
                fill_tok(toks, max_toks, s, i, TOK_TYPE);
            } else if (data[i] == '[') {
                size_t s = i++;
                while (i < len && data[i] != ']') i++;
                if (i < len) i++;
                if (i < len && data[i] == '(') {
                    while (i < len && data[i] != ')') i++;
                    if (i < len) i++;
                }
                fill_tok(toks, max_toks, s, i, TOK_PREPROC);
            } else if (data[i] == '|') {
                fill_tok(toks, max_toks, i, i + 1, TOK_PREPROC);
                i++;
            } else {
                i++;
            }
        }
        return 0;
    }
    return 0;
}
