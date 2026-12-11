/* x86 uses the same parameter-block adapter and runtime as ESP32. */
#include "../common/runtime_headers.h"
#include "../common/paramblock_backend.h"
static struct q9_runtime_state *runtime_state(void) { return q9e_state(); }
#include "../common/runtime.c"
