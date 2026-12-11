#ifndef Q9_ARM64_DEBUG_H
#define Q9_ARM64_DEBUG_H
#include "abi.h"
#include "debug_abi.h"
long q9_debug(struct q9a_debug_request *);
long q9_debug_reap(unsigned int);
long q9_debug_readline(char *,unsigned long);
#endif
