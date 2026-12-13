/* RV64 register entry and private state for the shared Q9 Tools runtime. */
#include "../common/runtime_headers.h"
struct result { int64_t value; uint64_t extra; };
static struct result service(unsigned int code, uint64_t a, uint64_t b)
{
    register uint64_t a0 __asm__("a0") = a, a1 __asm__("a1") = b;
    register uint64_t a2 __asm__("a2") = code==Q9A_I_CREATE?Q9A_PERM_DEFAULT:0;
    register uint64_t a3 __asm__("a3") = 0, a7 __asm__("a7") = code;
    __asm__ volatile("ecall" : "+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3)
                     : "r"(a7) : "memory", "cc");
    return (struct result){(int64_t)a0, a1};
}
static struct result service3(unsigned int code, uint64_t a, uint64_t b, uint64_t c)
{
    register uint64_t a0 __asm__("a0") = a, a1 __asm__("a1") = b;
    register uint64_t a2 __asm__("a2") = c, a7 __asm__("a7") = code;
    __asm__ volatile("ecall" : "+r"(a0), "+r"(a1), "+r"(a2)
                     : "r"(a7) : "memory", "cc");
    return (struct result){(int64_t)a0, a1};
}
static struct result service4(unsigned int code, uint64_t a, uint64_t b,
                              uint64_t c, uint64_t d)
{
    register uint64_t a0 __asm__("a0") = a, a1 __asm__("a1") = b;
    register uint64_t a2 __asm__("a2") = c, a3 __asm__("a3") = d;
    register uint64_t a7 __asm__("a7") = code;
    __asm__ volatile("ecall" : "+r"(a0), "+r"(a1), "+r"(a2), "+r"(a3)
                     : "r"(a7) : "memory", "cc");
    return (struct result){(int64_t)a0, a1};
}
static struct q9_runtime_state state;
static struct q9_runtime_state *runtime_state(void) { return &state; }
#include "../common/runtime.c"
#include "../common/native_io.h"
