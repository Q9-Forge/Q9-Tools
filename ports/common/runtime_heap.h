/* malloc and free, included by runtime.c. The name avoids heap.h, which programs such as the
 * AGI interpreter bring along themselves.
 * The system grants a process only a small number of memory blocks (64 on the native ports), so
 * many small allocations share one. The blocks grow while a program keeps allocating. A system
 * block goes back as soon as nothing in it is in use. */
#define HEAP_UNIT     16U               /* alignment and header size */
#define HEAP_FIRST    1U                /* flag in size: first block of a system block */
#define HEAP_GROW_MAX 0x100000U

struct heap_block {
    uint64_t size;                      /* with header, multiple of HEAP_UNIT, plus HEAP_FIRST */
    uint64_t reserved;
    struct heap_block *next;            /* only in a free block, part of the user's bytes */
};
/* A system block starts with its size in one unit. This also keeps the blocks of two
 * neighbouring system blocks apart, so they never merge. */
static size_t heap_bytes(const struct heap_block *b) { return (size_t)(b->size & ~(uint64_t)HEAP_FIRST); }
static size_t heap_size(const void *ptr)
{ return heap_bytes((const struct heap_block *)(const void *)((const unsigned char *)ptr-HEAP_UNIT))-HEAP_UNIT; }

/* Return a block to the sorted list and merge it with its free neighbours. */
static void heap_release(struct heap_block *b)
{
    struct q9_runtime_state *st=runtime_state();
    struct heap_block *before=NULL,**link=&st->heap;
    while(*link && (uintptr_t)*link<(uintptr_t)b) { before=*link;link=&before->next; }
    b->next=*link;
    if(b->next && (unsigned char *)b+heap_bytes(b)==(unsigned char *)b->next) {
        b->size+=b->next->size;b->next=b->next->next;
    }
    if(before && (unsigned char *)before+heap_bytes(before)==(unsigned char *)b) {
        before->size+=b->size;before->next=b->next;
    } else *link=b;
}
/* Get a system block for at least size bytes and add it to the list. */
static int heap_extend(size_t size)
{
    struct q9_runtime_state *st=runtime_state();
    size_t need=size+HEAP_UNIT,ask=need>st->heap_grow?need:st->heap_grow;
    struct result r=service(Q9A_SRQMEM,ask,0);
    if(r.value<0 && ask>need)r=service(Q9A_SRQMEM,need,0);
    if(r.value<0)return 0;
    if(st->heap_grow<HEAP_GROW_MAX)st->heap_grow*=2;
    uint64_t *start=(void *)(uintptr_t)r.value;*start=r.extra;
    struct heap_block *b=(void *)((unsigned char *)start+HEAP_UNIT);
    b->size=((r.extra-HEAP_UNIT)&~(uint64_t)(HEAP_UNIT-1))|HEAP_FIRST;
    heap_release(b);
    return 1;
}
void *malloc(size_t size)
{
    if(size>UINT32_MAX-4*HEAP_UNIT)return NULL;
    size_t need=((size?size:1)+2*HEAP_UNIT-1)&~(size_t)(HEAP_UNIT-1);
    for(int tries=0;tries<2;tries++) {
        for(struct heap_block **link=&runtime_state()->heap;*link;link=&(*link)->next) {
            struct heap_block *b=*link;
            size_t have=heap_bytes(b);
            if(have<need)continue;
            if(have-need>=2*HEAP_UNIT) {
                struct heap_block *rest=(void *)((unsigned char *)b+need);
                rest->size=have-need;rest->next=b->next;*link=rest;
                b->size=need|(b->size&HEAP_FIRST);
            } else *link=b->next;
            void *user=(unsigned char *)b+HEAP_UNIT;
            memset(user,0,heap_bytes(b)-HEAP_UNIT);     /* like memory from the system */
            return user;
        }
        if(!heap_extend(need))break;
    }
    return NULL;
}
void free(void *ptr)
{
    if(!ptr)return;
    struct q9_runtime_state *st=runtime_state();
    heap_release((void *)((unsigned char *)ptr-HEAP_UNIT));
    for(struct heap_block **link=&st->heap;*link;link=&(*link)->next) {
        struct heap_block *b=*link;
        if((uintptr_t)b>(uintptr_t)ptr)break;
        uint64_t *start=(void *)((unsigned char *)b-HEAP_UNIT);
        if(!(b->size&HEAP_FIRST) || heap_bytes(b)!=((*start-HEAP_UNIT)&~(uint64_t)(HEAP_UNIT-1)))continue;
        *link=b->next;
        if(st->heap_grow>HEAP_GROW_MIN)st->heap_grow/=2;
        (void)service(Q9A_SRTMEM,(uintptr_t)start,*start);
        break;
    }
}
