/* File receiver on an explicitly started, trusted serial session. */
#include "q9rt.h"
#include "q9endian.h"
#include "q9io_abi.h"
#include "q9boot_slots.h"
#ifndef Q9_SYNC_LIMIT
#define Q9_SYNC_LIMIT (2U<<20)
#endif
#define LIMIT Q9_SYNC_LIMIT
#ifndef Q9_SYNC_BLOCK
#define Q9_SYNC_BLOCK FRAME
#endif
#define FRAME 4096U
struct workspace {
    uint8_t packed[LIMIT], data[LIMIT], buf[FRAME+4];
};
static uint32_t crc(const uint8_t *p,unsigned n)
{
    unsigned v=~0U;
    while(n--) {
        v^=*p++;
        for(unsigned i=0;i<8;i++) v=(v>>1)^((v&1)?0xedb88320U:0);
    }
    return ~v;
}

static int session(struct workspace *);
static int read_file(const char *,uint8_t *,unsigned,unsigned *);
static int file_matches(const char *,uint8_t *,unsigned,unsigned);
#ifdef Q9_INSTALL_IMAGE
#include "removable.h"
#elif defined(Q9_SYNC_FIXED_BOOT)
#include "fixed.h"
#else
#include "recovery.h"
#endif

static int packet(uint8_t *p,unsigned n,const char *request)
{
    for(int attempt=0;attempt<5;attempt++) {
        if(emit(attempt?"R":request)) return -1;
        if(receive(p,n+4)) {
            if(STAGE_ALL) return -1;
            continue;
        }
        if(crc(p,n)==q9_getle32(p,n)) return 0;
    }
    return -1;
}

/* 1 read, 0 absent or too large, -1 I/O failure. */
static int read_file(const char *path,uint8_t *data,unsigned limit,unsigned *size)
{
    int fd=q9_open(path,Q9_READ);
    if(fd<0) return fd==-Q9_ERR_PNNF?0:-1;
    unsigned at=0;
    int error=file_size(fd,size);
    while(!error && *size<=limit && at<*size) {
        unsigned n=*size-at;
        int got=q9_read(fd,data+at,n>FRAME?FRAME:n);
        if(got<=0) { error=1; break; }
        at+=got;
    }
    if(q9_close(fd)<0 || error) return -1;
    return at==*size;
}
static int file_matches(const char *path,uint8_t *data,unsigned size,unsigned sum)
{
    unsigned n=0;
    int rc=read_file(path,data,size,&n);
    return rc==1?(n==size && crc(data,n)==sum):rc;
}
/* One length-delimited LZ4 block, decoded only into the fixed workspace. */
static int expand(struct workspace *w,unsigned n,unsigned size)
{
    unsigned in=0,out=0;
    while(in<n) {
        unsigned tag=w->packed[in++],len=tag>>4;
        if(len==15) {
            unsigned x;
            do { if(in==n) return -1; x=w->packed[in++];len+=x; } while(x==255);
        }
        if(len>n-in || len>size-out) return -1;
        memcpy(w->data+out,w->packed+in,len);
        out+=len;in+=len;
        if(in==n) break;
        if(n-in<2) return -1;
        unsigned back=q9_getle16(w->packed,in);
        in+=2;
        if(!back || back>out) return -1;
        len=tag&15;
        if(len==15) {
            unsigned x;
            do { if(in==n) return -1; x=w->packed[in++];len+=x; } while(x==255);
        }
        len+=4;
        if(len>size-out) return -1;
        while(len--) { w->data[out]=w->data[out-back];out++; }
    }
    return out==size?0:-1;
}
static int move_file(int dir,const char *old,const char *next)
{
    struct q9a_rename r={0};
    for(unsigned i=0;old[i];i++) r.old_name[i]=old[i];
    for(unsigned i=0;next[i];i++) r.new_name[i]=next[i];
    return rename_entry(dir,&r);
}
static int remove_file(const char *name)
{
    int rc=q9_delete(name,Q9_WRITE);
    return rc==-Q9_ERR_PNNF?0:rc;
}

static void suffix(char *dest,const char *path,const char *ext)
{
    while(*path) *dest++=*path++;
    while((*dest++=*ext++)) {}
}
static int publish(int dir,const char *path,unsigned leaf,int boot,int valid)
{
    char old[104];
    suffix(old,path,".old");
    if(boot) return q9_boot_publish(dir,valid,path,old,remove_file,move_file);
    char temp[64];
    suffix(temp,path+leaf,".new");
#ifndef Q9_SYNC_FIXED_BOOT
    if(remove_file(old)) return -1;
#endif
    int moved=move_file(dir,path+leaf,old+leaf);
    if(moved && moved!=-Q9_ERR_PNNF) return -1;
    if(!move_file(dir,temp,path+leaf)) {
#ifdef Q9_SYNC_FIXED_BOOT
        if(!moved) return remove_file(old);
#endif
        return 0;
    }
    if(!moved && move_file(dir,old+leaf,path+leaf)) return -2;
    return -1;
}
#ifndef PARENT_MODE
#define PARENT_MODE Q9_READ
#endif
static int open_parent(char *path,unsigned leaf)
{
    path[leaf-1]=0;
    int dir=q9_open(path,Q9_DIR|PARENT_MODE);
    path[leaf-1]='/';
    return dir;
}
static int store(struct workspace *w,char *name,unsigned leaf,int boot,unsigned size)
{
    int staged=boot || STAGE_ALL;
    char dest[104];
    suffix(dest,name,staged?".new":"");
    int valid=boot?valid_previous(w,size):0;
    if(valid<0) return -1;
#ifdef Q9_SYNC_FIXED_BOOT
    /* Never overwrite a pre-existing sibling or an interrupted update. */
    if(!absent(dest)) return -1;
    char old[104];
    suffix(old,name,".old");
    if(!absent(old)) return -1;
#endif
    int fd=q9_create(dest,Q9_WRITE,PERMS);
    if(fd<0) return -1;
    unsigned at=0;
    while(at<size) {
        unsigned n=size-at;
        if(n>FRAME) n=FRAME;
        int sent=q9_write(fd,w->data+at,n);
        if(sent<=0) break;
        at+=sent;
    }
    if(q9_close(fd)<0 || at!=size) return -1;
    unsigned n=0;
    if(read_file(dest,w->packed,size,&n)!=1 || n!=size) return -1;
    for(unsigned i=0;i<size;i++) if(w->packed[i]!=w->data[i]) return -1;
    if(!staged) return 1;
    int dir=open_parent(name,leaf);
    if(dir<0) return -1;
    int rc=commit()?-1:publish(dir,name,leaf,boot,valid);
    if(q9_close(dir)<0 || rc) return -1;
    return 1;
}
#ifdef Q9_SYNC_BOOT_ADAPTER
#include "banked.h"
#endif
static int sync_file(struct workspace *w)
{
    uint8_t *b=w->buf;
    unsigned size=q9_getle32(b,0),sum=q9_getle32(b,4),packed=q9_getle32(b,8);
    if(packed>size || !size || !packed || b[107]) return -1;
    const char *target=(const char *)b+12;
#ifdef Q9_SYNC_BOOT_ADAPTER
    if(q9_strieq(target,Q9_BOOT_PRIMARY)) {
        if(size<96 || size>BANK_LIMIT || packed!=size)return -1;
        int dir=q9_open(ROOT,Q9_DIR|Q9_UPDATE);
        if(dir<0)return -1;
        int result=sync_bank(w,dir,size,sum);
        return q9_close(dir)<0?-1:result;
    }
#endif
    if(size>LIMIT)return -1;
    if(!allowed(target,size)) return -1;
    char name[100]=ROOT "/";
    unsigned leaf=sizeof(ROOT);
    unsigned i=leaf;
    for(unsigned j=12;b[j];j++) {
        unsigned c=b[j];
        if(c=='/') {
            if(name[i-1]=='/' || name[i-1]=='.') return -1;
            name[i]=0;
            if(leaf==sizeof(ROOT) && (q9_strieq(name+leaf,Q9_BOOT_PRIMARY) ||
               q9_strieq(name+leaf,Q9_BOOT_STAGE) || q9_strieq(name+leaf,Q9_BOOT_BACKUP))) return -1;
            int dir=q9_open(name,Q9_DIR|Q9_READ);
            if(dir>=0) q9_close(dir);
            else if(dir!=-Q9_ERR_PNNF || q9_makdir(name,Q9_WRITE,PERMS)<0) return -1;
            leaf=i+1;
        } else if(!((c>='a'&&c<='z') || (c>='A'&&c<='Z') ||
                    (c>='0'&&c<='9') || c=='_' || c=='-' || (c=='.' && name[i-1]!='/'))) return -1;
        name[i++]=(char)c;
    }
    if(name[i-1]=='/' || name[i-1]=='.') return -1;
    name[i]=0;
    int boot=q9_strieq(target,Q9_BOOT_PRIMARY);
    if(q9_strieq(target,Q9_BOOT_STAGE) || q9_strieq(target,Q9_BOOT_BACKUP)) return -1;
    if(STAGE_ALL) {
        if(i-leaf>59) return -1;
        /* Probe rename support before accepting data on older SD installs. */
        int dir=open_parent(name,leaf);
        if(dir<0) return -1;
        int probe=move_file(dir,".",".");
        if(q9_close(dir)<0 || probe!=-215) return -1;
    }
    int matches=file_matches(name,w->data,size,sum);
    if(matches<0) return -1;
    if(matches) return boot && !valid_boot(w,size)?-1:0;
    if(!reuse(w,target,size,sum)) {
        for(unsigned at=0;at<packed;) {
            unsigned n=packed-at;
            if(n>Q9_SYNC_BLOCK) n=Q9_SYNC_BLOCK;
            if(packet(b,n,"B")) return -1;
            memcpy(w->packed+at,b,n);
            at+=n;
        }
        if(size==packed) memcpy(w->data,w->packed,size);
        else if(expand(w,packed,size)) return -1;
        if(crc(w->data,size)!=sum) return -1;
    }
    if(boot && !valid_boot(w,size)) return -1;
    return store(w,name,leaf,boot,size);
}
static int session(struct workspace *w)
{
#ifdef Q9_SYNC_BOOT_ADAPTER
    if(emit("Q9BANKS ")) return 244;
#endif
#ifdef Q9_SYNC_FIXED_BOOT
    if(emit("Q9FIXED Q9SYNC1")) return 244;
#else
    if(emit("Q9SLOTS Q9SYNC1")) return 244;
#endif
    while(!packet(w->buf,108,"H")) {
        if(!q9_getle32(w->buf,0)) return emit("K");
        int result=sync_file(w);
        if(result<0 || emit(result?"W":"S")) break;
    }
    emit("E");
    return 244;
}
