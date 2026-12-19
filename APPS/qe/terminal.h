#ifndef QEDIT_TERMINAL_H
#define QEDIT_TERMINAL_H
int term_open(void);
int term_close(void);
int term_read(void);
int term_read_timeout(int ms);
int term_ready(void);
void term_size(int *rows, int *cols);
void term_refresh_size(void);
int file_missing(const char *name);
#endif
