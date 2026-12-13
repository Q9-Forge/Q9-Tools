#include "../common/runtime_headers.h"
#include "../common/paramblock_backend.h"

static struct q9_runtime_state *runtime_state(void)
{
    uint32_t id = 0, bytes = 64, record[16];
    uint16_t priority;
    if (q9_id(&id, &priority) < 0 || q9_gprdsc(id, 2, record, &bytes) < 0)
        for (;;) {}
    return (void *)(uintptr_t)record[Q9X_PDA_STATICS / 4];
}

#include "../common/runtime.c"
