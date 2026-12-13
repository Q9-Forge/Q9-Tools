/* Raw serial transport and disk policy for a system with a RAM recovery bank. */
#include "q9boot_devices.h"
#define ROOT Q9_SATA_VOLUME
#define PERMS 0x3f
#define STAGE_ALL 0
static int emit(const char *s) { q9_puts(1,s); return 0; }
static int file_size(int fd,unsigned *size) { return q9_getstat(fd,Q9A_SS_SIZE,size); }
static int rename_entry(int fd,struct q9a_rename *r) { return q9_setstat(fd,Q9A_SS_RENAME,r); }
static int receive(uint8_t *p,unsigned n)
{
    unsigned idle=0,got=0;
    while(got<n) {
        unsigned avail=0;
        if(q9_getstat(0,1,&avail)<0 || !avail) {
            if(++idle>300) return -1;
            q9_sleep(2); /* One tick only yields in user state. */
            continue;
        }
        int k=q9_read(0,p+got,n-got);
        if(k<=0) return -1;
        got+=k;
        idle=0;
    }
    return 0;
}
/* Compare a staged stream with the recovery bank. This also prevents a
 * truncated primary at a clean module boundary displacing a good backup. */
static int inventory(const char *path,uint8_t *buf,const uint8_t *candidate,unsigned left)
{
    unsigned size=0;
    int rc=read_file(path,buf,Q9_BOOT_LIMIT,&size);
    if(rc!=1) return rc;
    if(!left || left>Q9_BOOT_LIMIT) return 0;
    unsigned count=0;
    while(left && size) {
        unsigned n=q9_boot_module(buf,size,0x4afc);
        unsigned next=q9_boot_module(candidate,left,0x4afc);
        if(!n || !next || (!count && !q9_boot_kernel(candidate)) ||
           !q9_boot_same_module(buf,candidate)) return 0;
        buf+=n;size-=n;
        candidate+=next;left-=next;
        ++count;
    }
    return !size && !left && count>=2;
}

static int valid_boot(struct workspace *w,unsigned size)
{ return inventory(Q9_RECOVERY_VOLUME "/" Q9_BOOT_PRIMARY,w->packed,w->data,size)==1; }
static int valid_previous(struct workspace *w,unsigned size)
{ return inventory(ROOT "/" Q9_BOOT_PRIMARY,w->packed,w->data,size); }
static int reuse(struct workspace *w,const char *target,unsigned size,unsigned sum)
{
    char local[101]=Q9_RECOVERY_VOLUME "/";
    memcpy(local+sizeof(Q9_RECOVERY_VOLUME),target,q9_strlen(target)+1);
    return file_matches(local,w->data,size,sum)==1;
}
static int allowed(const char *target,unsigned size)
{ (void)target; (void)size; return 1; }
static int commit(void) { return 0; }
int32_t q9_main(void *state,const Q9X_ForkParam *fp)
{
    struct workspace *w=state;
    if(!fp || fp->owner || fp->mem_size<sizeof(*w)) return 203;
    /* Raw Read bypasses line editing. Disable signal keys on this path
     * for the duration of the binary transfer, even across a failed sync. */
    char saved[32], raw[32];
    if(q9_getopt(0,saved)<0) return 225;
    memcpy(raw,saved,sizeof(raw));
    raw[1]=raw[4]=raw[5]=raw[6]=raw[7]=raw[16]=raw[17]=0;
    if(q9_setopt(0,raw)<0) return 225;
    int rc=session(w);
    return q9_setopt(0,saved)<0 ? 225 : rc;
}
