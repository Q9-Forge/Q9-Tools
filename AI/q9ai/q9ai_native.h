//-------------------------------------------------------------------------------------------------
// File:        q9ai_native.h
//
// Description: Names q9ai.c uses for its terminal and its AI channel, mapped to the services of
//              the 64-bit systems. The channel is a TCP connection the bridge opens to q9ai.
// Owner:       afoe / cla
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-30| 0.10| Initial version                                                          | cla
//---------+-----+--------------------------------------------------------------------------+------
#ifndef Q9AI_NATIVE_H
#define Q9AI_NATIVE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "q9rt.h"
#include "q9scf_options.h"
#include <SPF/BSD/errno.h>

#pragma GCC visibility push(hidden)
extern int ai_listen(const char *port);
extern int ai_ready(int path);
extern int ai_read(int path, char *data, int size);
extern int ai_write(int path, const char *data, int size);
extern int ai_lost(void);
extern int ai_close(int path);
extern int ai_raw(struct q9a_scf_path_options *saved);
extern int ai_restore(int path, struct q9a_scf_path_options *saved);
extern int ai_run(const char *command, const char *output);
extern int ai_change_dir(const char *name);
extern FILE *ai_fopen(const char *name, const char *mode);
extern size_t ai_print(const char *data, size_t size);
extern int ai_printf(const char *format, ...) __attribute__((format(printf, 1, 2)));
extern int ai_error(const char *format, ...) __attribute__((format(printf, 1, 2)));
extern int ai_flush(void);
#pragma GCC visibility pop

#define sgbuf               q9a_scf_path_options
#define _gs_rdy(path)       ai_ready(path)
#define _ss_opt(path, o)    ai_restore(path, o)
#define tsleep(ticks)       q9_sleep(ticks)
#define read(p, d, n)       ai_read(p, d, n)
#define write(p, d, n)      ai_write(p, d, n)
#define close(p)            ai_close(p)
#define chdir(name)         ai_change_dir(name)
#define unlink(name)        remove(name)
#define fopen(name, mode)   ai_fopen(name, mode)
#define printf              ai_printf
#define putchar(c)          ai_printf("%c", c)
#define fprintf(file, ...)  ai_error(__VA_ARGS__)       // q9ai uses it for stderr only
#define fflush(file)        ai_flush()
#define fwrite(d, s, n, f)  ((f) == stdout ? ai_print(d, n) : fwrite(d, s, n, f))
#endif
