/* ESP32 parameter-block entry and private state for the common runtime. */
#include "../common/runtime_headers.h"
#include "backend.h"
static struct q9_runtime_state *runtime_state(void) { return q9e_state(); }
#include "../common/runtime.c"
