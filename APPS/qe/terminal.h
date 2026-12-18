#ifndef QEDIT_TERMINAL_H
#define QEDIT_TERMINAL_H
int term_open(void);
int term_close(void);
int term_read(void);
void term_size(int *rows, int *cols);
int file_missing(const char *name);
#endif
