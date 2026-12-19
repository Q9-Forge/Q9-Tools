#ifndef QEDIT_SYNTAX_H
#define QEDIT_SYNTAX_H
#include <stddef.h>

#define SYN_OFF  0
#define SYN_C    1
#define SYN_ASM  2
#define SYN_MD   3

#define TOK_TEXT    0
#define TOK_KEYWORD 1
#define TOK_TYPE    2
#define TOK_STRING  3
#define TOK_NUMBER  4
#define TOK_COMMENT 5
#define TOK_PREPROC 6
#define TOK_COUNT   7

int syntax_detect(const char *filename);
const char *syntax_name(int mode);
int syntax_scan_comment(int mode, const char *data, size_t len, int in_comment);
int syntax_highlight_line(int mode, const char *data, size_t len,
                          unsigned char *toks, size_t max_toks, int in_comment);
#endif
