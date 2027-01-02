/* malloc and free of the runtime with a system that grants 64 blocks, like the native kernels. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#undef NULL
#define NULL ((void *)0)
enum { BLOCKS = 64, SYSTEM = 1, SYSTEM_RETURN = 2, SLOTS = 4000, ROUNDS = 400000 };
#define Q9A_SRQMEM SYSTEM
#define Q9A_SRTMEM SYSTEM_RETURN
#define HEAP_GROW_MIN 1024U
struct heap_block;
struct q9_runtime_state { struct heap_block *heap; uint32_t heap_grow; };
struct result { int64_t value; uint64_t extra; };
static struct q9_runtime_state state = {NULL, HEAP_GROW_MIN};
static struct q9_runtime_state *runtime_state(void) { return &state; }
static struct { void *address; uint64_t size; } grants[BLOCKS];
static uint64_t limit = UINT64_MAX;
void *calloc(size_t, size_t);
#ifdef __APPLE__
void system_free(void *) __asm__("_free");
#else
void system_free(void *) __asm__("free");
#endif
static struct result service(unsigned code, uint64_t a, uint64_t b)
{
    for (unsigned i = 0; i < BLOCKS; i++) {
        if (code == SYSTEM && !grants[i].address) {
            if (a > limit) break;
            grants[i].size = (a + 15) & ~15ULL;
            grants[i].address = calloc(1, grants[i].size);
            return (struct result){(int64_t)(uintptr_t)grants[i].address, grants[i].size};
        }
        if (code == SYSTEM_RETURN && grants[i].address == (void *)(uintptr_t)a) {
            assert(grants[i].size == b);
            system_free(grants[i].address);
            grants[i].address = NULL;
            return (struct result){0, 0};
        }
    }
    assert(code == SYSTEM);
    return (struct result){-237, 0};
}
#define malloc q9_malloc
#define free q9_free
#include "../runtime_heap.h"
static unsigned granted(void)
{
    unsigned n = 0;
    for (unsigned i = 0; i < BLOCKS; i++) n += grants[i].address != NULL;
    return n;
}
static uint32_t seed = 1;
static unsigned pick(unsigned n) { seed = seed * 1664525u + 1013904223u; return (seed >> 8) % n; }

int main(void)
{
    static unsigned char *held[SLOTS];
    static size_t sizes[SLOTS];
    unsigned most = 0;
    for (unsigned round = 0; round < ROUNDS; round++) {
        unsigned i = pick(SLOTS);
        if (held[i]) {
            for (size_t k = 0; k < sizes[i]; k++) assert(held[i][k] == (unsigned char)i);
            q9_free(held[i]);
            held[i] = NULL;
        } else {
            sizes[i] = pick(50) ? pick(200) : pick(60000);
            held[i] = q9_malloc(sizes[i]);
            assert(held[i] && !((uintptr_t)held[i] & 15) && heap_size(held[i]) >= sizes[i]);
            for (size_t k = 0; k < sizes[i]; k++) assert(!held[i][k]);
            memset(held[i], (int)i, sizes[i]);
        }
        if (granted() > most) most = granted();
    }
    for (unsigned i = 0; i < SLOTS; i++) q9_free(held[i]);
    assert(!granted() && !state.heap);                      /* everything went back */
    /* Little memory left: ask for no more than needed. */
    state.heap_grow = HEAP_GROW_MAX;
    limit = 200;
    void *small = q9_malloc(100);
    assert(small && !q9_malloc(4000));
    q9_free(small);
    assert(!granted() && !q9_malloc(UINT32_MAX));
    printf("PASS heap: %d random steps, %d allocations in at most %u of %d system blocks; ASan/UBSan\n",
           ROUNDS, SLOTS / 2, most, BLOCKS);
    return 0;
}
