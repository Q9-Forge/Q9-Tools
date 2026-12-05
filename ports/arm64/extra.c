/* Bounded private heap and ordinary C helpers for the larger file utilities. */
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "abi.h"
struct block { size_t size; struct block *next; uint64_t free,reserved; };
static unsigned char heap[256*1024] __attribute__((aligned(16)));
static struct block *first;
void *malloc(size_t size)
{
    if(!size || size>sizeof(heap)-sizeof(struct block)) return NULL;
    size=(size+15)&~(size_t)15;
    if(!first) { first=(void *)heap;*first=(struct block){sizeof(heap)-sizeof(*first),0,1,0}; }
    for(struct block *b=first;b;b=b->next) if(b->free && b->size>=size) {
        if(b->size-size>=sizeof(*b)+16) {
            struct block *tail=(void *)((unsigned char *)(b+1)+size);
            *tail=(struct block){b->size-size-sizeof(*b),b->next,1,0};b->next=tail;b->size=size;
        }
        b->free=0;return b+1;
    }
    return NULL;
}
void free(void *p)
{
    if(!p) return;
    struct block *b=(struct block *)p-1;b->free=1;
    for(b=first;b && b->next;) {
        if(b->free && b->next->free) { b->size+=sizeof(*b)+b->next->size;b->next=b->next->next; }
        else b=b->next;
    }
}
void *calloc(size_t n,size_t size)
{ if(n && size>SIZE_MAX/n) return NULL;void *p=malloc(n*size);if(p) memset(p,0,n*size);return p; }
void *realloc(void *p,size_t size)
{ if(!p) return malloc(size);if(!size) { free(p);return NULL; }struct block *b=(struct block *)p-1;
  if(b->size>=size) return p;void *q=malloc(size);if(q) { memcpy(q,p,b->size);free(p); }return q; }
char *strstr(const char *s,const char *needle) { size_t n=strlen(needle);if(!n) return (char *)s;for(;*s;s++) if(!strncmp(s,needle,n)) return (char *)s;return NULL; }
char *strncpy(char *d,const char *s,size_t n) { char *start=d;while(n--) { *d++=*s;if(*s) s++; }return start; }
char *strcat(char *d,const char *s) { strcpy(d+strlen(d),s);return d; }
char *strncat(char *d,const char *s,size_t n) { char *end=d+strlen(d);while(n-- && *s) *end++=*s++;*end=0;return d; }
void *memmove(void *d,const void *s,size_t n) { unsigned char *a=d;const unsigned char *b=s;if((uintptr_t)a>(uintptr_t)b) while(n) { n--;a[n]=b[n]; }else for(size_t i=0;i<n;i++) a[i]=b[i];return d; }
void qsort(void *base,size_t count,size_t size,int (*compare)(const void *,const void *))
{
    if(!size || count>SIZE_MAX/size) return;
    unsigned char *a=base;
    for(size_t gap=count/2;gap;gap/=2) for(size_t i=gap;i<count;i++)
        for(size_t j=i;j>=gap && compare(a+(j-gap)*size,a+j*size)>0;j-=gap)
            for(size_t b=0;b<size;b++) { unsigned char tmp=a[j*size+b];a[j*size+b]=a[(j-gap)*size+b];a[(j-gap)*size+b]=tmp; }
}
void exit(int status)
{
    register uint64_t x0 __asm__("x0")=(unsigned)status;
    register uint64_t x8 __asm__("x8")=Q9A_EXIT;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8) : "memory");for(;;) {}
}

void *memchr(const void *p,int c,size_t n) { const unsigned char *s=p;for(size_t i=0;i<n;i++) if(s[i]==(unsigned char)c) return (void *)(s+i);return NULL; }
