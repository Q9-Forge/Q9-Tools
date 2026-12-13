/* Freestanding 64-bit arithmetic for 32-bit targets without a compatible libgcc. */
#include <stdint.h>
static uint64_t divide(uint64_t n,uint64_t d,uint64_t *remainder)
{
    uint64_t q=0,r=0;
    if(!d){*remainder=n;return UINT64_MAX;}
    for(unsigned int i=0;i<64;i++) {
        unsigned int carry=(unsigned int)(r>>63);
        r=(r<<1)|(n>>63);n<<=1;q<<=1;
        if(carry || r>=d){r-=d;q|=1;}
    }
    *remainder=r;return q;
}
uint64_t __udivdi3(uint64_t n,uint64_t d){uint64_t r;return divide(n,d,&r);}
uint64_t __umoddi3(uint64_t n,uint64_t d){uint64_t r;divide(n,d,&r);return r;}
int64_t __divdi3(int64_t n,int64_t d)
{
    uint64_t r,un=n<0?0-(uint64_t)n:(uint64_t)n,ud=d<0?0-(uint64_t)d:(uint64_t)d;
    uint64_t q=divide(un,ud,&r);return (int64_t)((n<0)!=(d<0)?0-q:q);
}
int64_t __moddi3(int64_t n,int64_t d)
{
    uint64_t r;divide(n<0?0-(uint64_t)n:(uint64_t)n,d<0?0-(uint64_t)d:(uint64_t)d,&r);
    return (int64_t)(n<0?0-r:r);
}
uint32_t __bswapsi2(uint32_t value)
{
    uint32_t out=0;
    for(unsigned int i=0;i<4;i++) {
        __asm__ volatile("" : "+r"(value));
        out=(out<<8)|(value&255U);value>>=8;
    }
    return out;
}
