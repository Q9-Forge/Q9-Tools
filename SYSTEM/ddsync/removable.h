/* Removable media profile. Keep the polled SCF path printable and bounded. */
#include <programs/user.h>
#include "q9scf_options.h"
#include "boot_modules.h"
#define ROOT "/dd"
#define PERMS 0x333
#define STAGE_ALL 1
#ifndef Q9_INSTALL_TEST
void *memcpy(void *dest,const void *src,size_t n)
{
    for(size_t i=0;i<n;i++) ((uint8_t *)dest)[i]=((const uint8_t *)src)[i];
    return dest;
}
/* Freestanding program: aggregate initialization can emit this helper. */
void *memset(void *destination,int value,size_t size)
{
    unsigned char *p=destination;for(size_t i=0;i<size;i++) p[i]=(unsigned char)value;return destination;
}
#endif
static int console=-1;
static int emit(const char *text)
{ return call3(Q9A_I_WRITE,console,(uintptr_t)text,length(text)).value==(int64_t)length(text)?0:-1; }
static int line(char text[256])
{
    int64_t n=call3(Q9A_I_READLN,console,(uintptr_t)text,255).value;
    if(n<=0 || n>255 || text[n-1]!=13) return -1;
    text[n-1]=0;return (int)n-1;
}
static int digit(unsigned char c)
{ return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1; }
static int receive(uint8_t *p,unsigned n)
{
    char text[256];
    while(n) {
        unsigned chunk=n>120?120:n;
        if(line(text)!=(int)(2*chunk)) return -1;
        for(unsigned i=0;i<chunk;i++) {
            int hi=digit(text[2*i]),lo=digit(text[2*i+1]);
            if(hi<0 || lo<0) return -1;
            *p++=(uint8_t)((hi<<4)|lo);
        }
        if(emit("A")) return -1;
        n-=chunk;
    }
    return 0;
}
static int file_size(int fd,unsigned *size)
{
    int64_t n=call(Q9A_I_GETSTT,fd,Q9A_SS_SIZE).value;
    if(n<0 || n>UINT32_MAX) return -1;
    *size=(unsigned)n;
    return 0;
}
static int rename_entry(int fd,struct q9a_rename *r)
{ return (int)call4(Q9A_I_SETSTT,fd,Q9A_SS_RENAME,(uintptr_t)r,sizeof(*r)).value; }
static int valid_boot(struct workspace *w,unsigned size)
{ return q9_native_boot_valid(w->data,size); }
static int valid_previous(struct workspace *w,unsigned size)
{
    (void)size;
    unsigned n=0;
    int rc=read_file(Q9_BOOT_VOLUME "/" Q9_BOOT_PRIMARY,w->packed,Q9_BOOT_LIMIT,&n);
    return rc==1?q9_native_boot_valid(w->packed,n):rc;
}
/* The boot file and the loader image may live on a volume of their own. */
#define TARGET_ROOT(path) (equal(path,Q9_BOOT_PRIMARY) || equal(path,Q9_INSTALL_IMAGE) ? Q9_BOOT_VOLUME : ROOT)
static int reuse(struct workspace *w,const char *target,unsigned size,unsigned sum)
{ (void)w; (void)target; (void)size; (void)sum; return 0; }
static int component(const char *p,size_t n)
{
    if(!n || n>24) return 0;
    for(size_t i=0;i<n;i++) if(!((p[i]>='a'&&p[i]<='z') || (p[i]>='A'&&p[i]<='Z') ||
        (p[i]>='0'&&p[i]<='9') || p[i]=='_' || p[i]=='-')) return 0;
    return 1;
}
static int named(const char *path,const char *prefix,const char *suffix)
{
    while(*prefix) if(*path++!=*prefix++) return 0;
    size_t n=length(path),ext=length(suffix);
    return n>ext && equal(path+n-ext,suffix) && component(path,n-ext);
}
static int allowed(const char *path,unsigned size)
{
#ifdef Q9_ENROLL_PI400
    /* Explicit, RAM-only provisioning build. Never accept the Wi-Fi key. */
    if(equal(path,"SYS/sshhost.der") || equal(path,"ETC/sshhost.der")) return size<=1024;
    if(equal(path,"SYS/sshuser.bin")) return size<=512;
    if(equal(path,"SYS/WIFI/brcmfmac43456-sdio.bin")) return size==593869;
    if(equal(path,"SYS/WIFI/brcmfmac43456-sdio.txt")) return size==2053;
    if(equal(path,"SYS/WIFI/brcmfmac43456-sdio.clm_blob")) return size==7163;
#endif
    if(named(path,"GAMES/",".agi")) return 1;
    if(size>0x100000) return 0;
    return equal(path,Q9_BOOT_PRIMARY) || equal(path,Q9_INSTALL_IMAGE) ||
           equal(path,"startup") || equal(path,"SYS/walk.ike") ||
           named(path,"CMDS/","") || named(path,"SCRIPTS/","") ||
           named(path,"GAMES/",".z3") || named(path,"SYS/FONTS/",".fnt") ||
           named(path,"SYS/KEYMAPS/","") ||
           named(path,"AUDIO/",".wav") || named(path,"IMAGES/",".jpg") ||
           equal(path,"SYS/CURSORS/arrow.cur") || equal(path,"SYS/CURSORS/resize.cur") ||
           equal(path,"SYS/CURSORS/edges.cur");
}
static int commit(void)
{
    char text[256];
    return emit("V") || line(text)<0 || !equal(text,"COMMIT");
}
int q9a_program(const char *args)
{
    if (q9_help_requested(args, ~0U)) {
        q9_putln(1, "Usage: ddsync\rPurpose: Receive a host-initiated file update.");
        return 0;
    }
    char text[256];
    struct q9a_scf_path_options options;
    console=q9_open("/t0",Q9_UPDATE);
    if(console<0) console=q9_open("/term",Q9_UPDATE);
    if(console<0) return 1;
    if(call4(Q9A_I_GETSTT,console,Q9A_SS_PATHOPT,(uintptr_t)&options,sizeof(options)).value) goto failed;
    options.pd_echo=0;options.pd_case=0;
    if(call4(Q9A_I_SETSTT,console,Q9A_SS_PATHOPT,(uintptr_t)&options,sizeof(options)).value) goto failed;
    if(line(text)<0 || !equal(text,"HELLO")) goto failed;
    struct result mem=request_memory(sizeof(struct workspace),0);
    if(mem.value<=0) goto failed;
    struct workspace *w=(void *)(uintptr_t)mem.value;
    int rc=session(w);
    (void)return_memory(w,mem.extra);
    if(rc || line(text)<0 || (!equal(text,"DONE") && !equal(text,"BOOT"))) goto failed;
    int boot=equal(text,"BOOT");
    if(emit("K") || (boot && (line(text)<0 || !equal(text,"GO")))) goto failed;
    q9_close(console);
    return boot && call(Q9A_POWER,2,0).value?1:0;
failed:
    emit("E");
    q9_close(console);
    return 1;
}
