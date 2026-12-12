/* ARM64 register entry and private state for the common runtime. */
#include "../common/runtime_headers.h"
struct result { int64_t value; uint64_t extra; };
static struct result service(unsigned int code, uint64_t a, uint64_t b)
{
    register uint64_t x0 __asm__("x0") = a, x1 __asm__("x1") = b;
    register uint64_t x2 __asm__("x2") = code==Q9A_I_CREATE?Q9A_PERM_DEFAULT:0, x3 __asm__("x3")=0;
    register uint64_t x8 __asm__("x8") = code;
    __asm__ volatile("svc #0" : "+r"(x0), "+r"(x1), "+r"(x2), "+r"(x3) : "r"(x8) : "memory", "cc");
    return (struct result){(int64_t)x0, x1};
}
static struct result service3(unsigned int code, uint64_t a, uint64_t b, uint64_t c)
{
    register uint64_t x0 __asm__("x0") = a, x1 __asm__("x1") = b, x2 __asm__("x2") = c;
    register uint64_t x8 __asm__("x8") = code;
    __asm__ volatile("svc #0" : "+r"(x0), "+r"(x1), "+r"(x2) : "r"(x8) : "memory", "cc");
    return (struct result){(int64_t)x0, x1};
}
static struct result service4(unsigned int code, uint64_t a, uint64_t b, uint64_t c, uint64_t d)
{
    register uint64_t x0 __asm__("x0") = a, x1 __asm__("x1") = b, x2 __asm__("x2") = c, x3 __asm__("x3") = d;
    register uint64_t x8 __asm__("x8") = code;
    __asm__ volatile("svc #0" : "+r"(x0), "+r"(x1), "+r"(x2), "+r"(x3) : "r"(x8) : "memory", "cc");
    return (struct result){(int64_t)x0, x1};
}
static struct q9_runtime_state state;
static struct q9_runtime_state *runtime_state(void) { return &state; }
#include "../common/runtime.c"

static error_code line_io(unsigned code, path_id path, const void *buffer, u_int32 *count)
{
    if (!count) return 225;
    int64_t n = service3(code, path, (uintptr_t)buffer, *count).value;
    if (n < 0) { *count = 0; return (error_code)-n; }
    *count = (u_int32)n;
    return 0;
}
error_code _os_readln(path_id path, void *buffer, u_int32 *count)
{
    return line_io(Q9A_I_READLN, path, buffer, count);
}
error_code _os_writln(path_id path, const void *buffer, u_int32 *count)
{
    return line_io(Q9A_I_WRITLN, path, buffer, count);
}

/* Device table tokens are opaque and may survive the attaching process. */
void *attach(const char *name, int mode)
{
    int64_t id = service(Q9A_I_ATTACH, (uintptr_t)name, (unsigned)mode).value;
    return id > 0 ? (void *)(uintptr_t)id : NULL;
}
int detach(void *device)
{
    return (int)service(Q9A_I_DETACH, (uintptr_t)device, 0).value;
}
