/* Native Q9 register binding comes from the target kernel ABI. */
#include "runtime_headers.h"
#include "native_call.h"

struct result { int64_t value; uint64_t extra; };

static struct result service4(unsigned code, uint64_t a, uint64_t b, uint64_t c, uint64_t d)
{
    struct q9_native_result result = q9_native_call(code, a, b, c, d);
    return (struct result){result.value, result.extra};
}

static struct result service3(unsigned code, uint64_t a, uint64_t b, uint64_t c)
{
    /* The stream loops continue on short transfers. Never split line I/O. */
    if ((code == Q9A_I_WRITE || code == Q9A_I_READ) && c > Q9A_MAX_IO)
        c = Q9A_MAX_IO;
    return service4(code, a, b, c, 0);
}

static struct result service(unsigned code, uint64_t a, uint64_t b)
{
    return service3(code, a, b, code == Q9A_I_CREATE ? Q9A_PERM_DEFAULT : 0);
}

#ifdef Q9_NATIVE_DATA_BASE
_Static_assert(sizeof(struct q9_runtime_state)<=Q9_NATIVE_DATA_SIZE, "runtime data allocation");
static struct q9_runtime_state *runtime_state(void) { return Q9_NATIVE_DATA_BASE(); }
#ifdef Q9_TOOL_PRIVATE_BYTES
void *q9e_tool_storage(void) { return (unsigned char *)runtime_state()+Q9_NATIVE_DATA_SIZE; }
#endif
#else
static struct q9_runtime_state state;
static struct q9_runtime_state *runtime_state(void) { return &state; }
#endif
#include "runtime.c"
#include "native_io.h"
