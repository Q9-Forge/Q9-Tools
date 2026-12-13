/* Disk policy for a system with a RAM recovery bank. */
#include "q9boot_devices.h"
#define ROOT Q9_SATA_VOLUME
#define PERMS 0x3f
#define STAGE_ALL 0
#include "raw.h"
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
