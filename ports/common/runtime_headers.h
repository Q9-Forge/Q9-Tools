#ifndef Q9_RUNTIME_HEADERS_H
#define Q9_RUNTIME_HEADERS_H
/* Shared freestanding runtime declarations and internal request vocabulary. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <module.h>
#include <process.h>
#include <signal.h>
#include <sg_codes.h>
#include <modes.h>
#include <UNIX/stat.h>
#include "abi.h"
#include <dir.h>


struct q9_runtime_state {
    unsigned char errors[32], eof[32], skip_lf[32];
    unsigned char out_kind[32];         /* output kind of each path, see out_lines() */
    unsigned short unget[32];           /* ungetc: character + 1, 0 = none */
    char *strtok_next;                  /* strtok: where the next call goes on */
    struct tm calendar;
    uint32_t param_size;                /* raw fork parameter block size */
    const char *params;                 /* raw fork parameter block (for getenv) */
    char *env_buf;                      /* scratch buffer for getenv() return value */
    struct heap_block *heap;            /* malloc: free blocks, sorted by address */
    uint32_t heap_grow;                 /* malloc: size of the next system block */
};
#endif
