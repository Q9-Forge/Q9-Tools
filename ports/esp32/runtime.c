#include "../common/runtime_headers.h"
#include "../common/paramblock_backend.h"

static struct q9_runtime_state *runtime_state(void)
{
    struct q9_runtime_state *state;
    __asm__("mov %0,a12" : "=a"(state));
    return state;
}

#include "../common/runtime.c"
