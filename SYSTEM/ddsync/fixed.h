/* The ordinary file path accepts individual commands. A bank adapter
 * handles Q9Boot separately. Reserve four bytes of the RBF leaf for staging. */
#define ROOT "/dd"
#define PERMS 0x3f
#define STAGE_ALL 1
#define PARENT_MODE Q9_UPDATE
#include "raw.h"

static int absent(const char *path)
{
    int fd=q9_open(path,Q9_READ);
    if(fd>=0) q9_close(fd);
    return fd==-Q9_ERR_PNNF;
}
static int allowed(const char *target,unsigned size)
{
    (void)size;
    if(target[0]!='C' || target[1]!='M' || target[2]!='D' ||
       target[3]!='S' || target[4]!='/') return 0;
    const char *leaf=target+5;
    unsigned n=0;
    while(leaf[n]) {
        if(leaf[n]=='/' || ++n>24) return 0;
    }
    return n && (n<4 || (!q9_strieq(leaf+n-4,".new") && !q9_strieq(leaf+n-4,".old")));
}
static int valid_boot(struct workspace *w,unsigned size) { (void)w;(void)size;return 0; }
static int valid_previous(struct workspace *w,unsigned size) { (void)w;(void)size;return -1; }
static int reuse(struct workspace *w,const char *target,unsigned size,unsigned sum)
{ (void)w;(void)target;(void)size;(void)sum;return 0; }
