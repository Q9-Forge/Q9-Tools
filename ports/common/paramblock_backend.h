/* Translate the shared runtime's snapshot requests to Q9's parameter-block ABI.
 * Q9A_* identifiers here are internal adapter requests, never Xtensa syscalls. */
#define q9_gblkmp q9_native_gblkmp
#include "q9rt.h"
#undef q9_gblkmp
#include "q9k_svcnum.h"
#include "q9k_mdnode.h"
#include "q9k_osglob.h"
#include "q9k_osproc.h"
#include "q9k_config.h"
#include "q9module_32.h"
static struct q9_runtime_state *runtime_state(void);
/* The runtime keeps the first 256 bytes of the module data; the tool's globals follow. */
_Static_assert(sizeof(struct q9_runtime_state) <= 256, "runtime state exceeds its 256 bytes");
void *q9e_tool_storage(void) { return (unsigned char *)runtime_state()+256; }
static uint32_t word(const void *data, unsigned int offset)
{
    const unsigned char *p=(const unsigned char *)data+offset;
    return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static uint16_t half(const void *data, unsigned int offset)
{ return (uint16_t)word(data,offset); }
static void pb(uint32_t *b, uint16_t code)
{ memset(b,0,40); b[0]=code|0x10000U; b[2]=40; }
/* Pass opaque device handles through the service block. */
#include "q9iosvc_32.h"
_Static_assert(FAM_ATTACH_LOOKUP == Q9_IO_ATTACH_LOOKUP &&
               FAM_ATTACH_ENSURE == Q9_IO_ATTACH_ENSURE, "attach modes");

void *attach(const char *name, int mode)
{
    uint8_t block[Q9_IO_ATTACH_SIZE] = {0};
    q9_putle16(block, Q9_PB_CODE, Q9_IO_ATTACH);
    q9_putle16(block, Q9_PB_EDITION, 1);
    q9_putle32(block, Q9_PB_PARAM_SIZE, sizeof(block));
    q9_putle32(block, Q9_IO_ATTACH_NAME, (uintptr_t)name);
    q9_putle16(block, Q9_IO_ATTACH_MODE, mode ? (unsigned)mode : Q9_UPDATE);
    if (q9rt_syscall(block)) return NULL;
    return (void *)(uintptr_t)q9_getle32(block, Q9_IO_ATTACH_DEV);
}

int detach(void *device)
{
    uint8_t block[Q9_IO_DETACH_SIZE] = {0};
    q9_putle16(block, Q9_PB_CODE, Q9_IO_DETACH);
    q9_putle16(block, Q9_PB_EDITION, 1);
    q9_putle32(block, Q9_PB_PARAM_SIZE, sizeof(block));
    q9_putle32(block, Q9_IO_DETACH_DEV, (uintptr_t)device);
    return -(int)q9rt_syscall(block);
}

int q9_device_next(u_int32 cursor, struct q9a_device_info *record)
{
    uint8_t block[Q9_IO_GETDL_REPORT_SIZE] = {0};
    q9_putle16(block, Q9_PB_CODE, Q9_IO_GETDL);
    q9_putle16(block, Q9_PB_EDITION, Q9_IO_GETDL_REPORT);
    q9_putle32(block, Q9_PB_PARAM_SIZE, sizeof(block));
    q9_putle32(block, Q9_IO_GETDL_CURSOR, cursor);
    q9_putle32(block, Q9_IO_GETDL_BUFFER, (uintptr_t)record);
    int error = q9rt_syscall(block);
    return error ? -error : (int)q9_getle32(block, Q9_IO_GETDL_CURSOR);
}

int q9_path_report(u_int32 path, struct q9a_path_info *record, u_int32 kind, u_int32 after)
{
    uint8_t block[Q9_IO_GETPD_REPORT_SIZE] = {0};
    q9_putle16(block, Q9_PB_CODE, Q9_IO_GETPD);
    q9_putle16(block, Q9_PB_EDITION, Q9_IO_GETPD_REPORT);
    q9_putle32(block, Q9_PB_PARAM_SIZE, sizeof(block));
    q9_putle32(block, Q9_IO_GETPD_PATH, path);
    q9_putle32(block, Q9_IO_GETPD_BUFFER, (uintptr_t)record);
    q9_putle32(block, Q9_IO_GETPD_KIND, kind);
    q9_putle32(block, Q9_IO_GETPD_AFTER, after);
    int error = q9rt_syscall(block);
    return error ? -error : (int)q9_getle32(block, Q9_IO_GETPD_PATH);
}

static int system_value(uint32_t offset, uint32_t size, uint32_t *value)
{
    uint32_t block[10];
    pb(block,Q9_SVC_GETSYS);block[3]=offset;block[4]=size;
    int error=-(int)q9rt_syscall(block);
    if(error)return error;
    *value=block[5];return 0;
}
static int memory_map(uint32_t *map, uint32_t bytes, Q9X_MemInfo *info)
{
    uint32_t b[10]; pb(b,Q9_SVC_GBLKMP);
    b[4]=(uintptr_t)map; b[5]=bytes;
    uint32_t error=q9rt_syscall(b);
    if(info) memcpy(info,b+6,sizeof(*info));
    return -(int)error;
}
static int module_at(unsigned int index, struct q9a_module *out)
{
    unsigned char nodes[Q9X_MD_NODE_SIZE]; uint32_t n=0,cursor=0;
    for (;;) {
        uint32_t request[10];pb(request,Q9_SVC_GMODDR);
        request[0]=Q9_SVC_GMODDR|0x30000U;
        request[3]=(uintptr_t)nodes;request[4]=sizeof(nodes);request[5]=cursor;
        int rc=-(int)q9rt_syscall(request); if(rc<0)return rc;
        if(!request[4])break;
        cursor=request[5];
        unsigned char *p=nodes;
        if(word(p,Q9X_MD_STATUS)&Q9X_MDS_DIRECTORY)continue;
        if(n++!=index)continue;
        const Q9_ModuleHeader *h=(const void *)(uintptr_t)word(p,Q9X_MD_MODULE);
        memset(out,0,sizeof(*out)); out->address=(uintptr_t)h;
        out->size=h->size; out->links=half(p,Q9X_MD_LINKS);
        out->type=h->type_lang>>8; out->language=h->type_lang&255;
        out->data_size=h->data; out->owner=h->owner.value; out->access=h->access;
        out->attrrev=h->attr_rev; out->edition=h->edition;
        const char *name=(const char *)h+h->name;
        for(unsigned int i=0;i<31 && name[i];i++)out->name[i]=name[i];
        return 0;
    }
    return -221;
}
static int q9_process_is_kernel(const struct q9a_process *p)
{
    const Q9_ModuleHeader *module = (const void *)(uintptr_t)p->module_address;
    return !module || (module->type_lang >> 8) == Q9X_MT_SYSTEM;
}
#define Q9_PROCESS_IS_KERNEL(p) q9_process_is_kernel(p)

static int process_at(unsigned int index, struct q9a_process *out)
{
    uint32_t table[Q9X_CFG_NPROC+1], bytes=sizeof(table), found=0;
    if(q9_gprdbt(table,&bytes)<0)return -225;
    for(unsigned int pid=1;pid<=table[0] && pid<=Q9X_CFG_NPROC;pid++) {
        if(!table[pid] || found++!=index)continue;
        unsigned char desc[512], data[256]; uint32_t dl=sizeof(desc), pl=sizeof(data);
        if(q9_gprdsc(pid,1,desc,&dl)<0 || q9_gprdsc(pid,2,data,&pl)<0)return -225;
        memset(out,0,sizeof(*out)); out->pid=pid; out->parent=word(desc,Q9X_OD_PARENT);
        unsigned int q=word(desc,Q9X_OD_QUEUE);
        out->state=q=='*'?Q9A_RUNNING:q=='a'?Q9A_READY:q=='s'?Q9A_SLEEPING:q=='w'?Q9A_WAITING:q=='z'?Q9A_SUSPENDED:Q9A_ZOMBIE;
        out->owner=word(data,Q9X_PDA_USER); out->priority=half(desc,Q9X_OD_PRIORITY);
        out->queue_age=half(desc,Q9X_OD_AGE);
        out->user_ticks=word(desc,Q9X_OD_USER_TICKS); out->system_ticks=word(desc,Q9X_OD_SYSTEM_TICKS);
        out->io_calls=word(desc,Q9X_OD_I_CALLS); out->calls=out->io_calls+word(desc,Q9X_OD_F_CALLS);
        /* Service numbers differ between the two ABIs; don't mislabel one. */
        out->last_service=UINT64_MAX;
        const Q9_ModuleHeader *h=(const void *)(uintptr_t)word(data,Q9X_PDA_MODULE);
        out->module_address=(uintptr_t)h;
        const char *name=h?(const char *)h+h->name:"<kernel>";
        out->memory=word(desc,Q9X_OD_OWNED_MEMORY);
        out->preemptions=out->read_bytes=out->written_bytes=UINT64_MAX;
        uint32_t uptime=0,rate=0;
        if(system_value(Q9X_OG_UPTIME_TICKS,4,&uptime) ||
           system_value(Q9X_OG_TICKS_SEC,2,&rate) || !rate) out->age_ticks=UINT64_MAX;
        else out->age_ticks=(uint64_t)(uptime-word(desc,Q9X_OD_START_TICKS))*100U/rate;
        for(unsigned int i=0;i<31 && name[i];i++)out->name[i]=name[i];
        return 0;
    }
    return -221;
}
/* Prefer IOMan's resolved path. Older systems can walk RBF parent records. */
static int directory_path(unsigned mode,char out[256])
{
    char relative[256]=".", suffix[256]="", device[256];
    unsigned length=1;
    for(unsigned depth=0;depth<80;depth++) {
        int fd=q9_open(relative,mode|0x81U),rc;
        unsigned char record[32];uint32_t self=0,parent=0;
        if(fd<0)return fd;
        if(!depth) {
#ifdef Q9A_SS_DIRPATH
            rc=q9_getstat(fd,Q9A_SS_DIRPATH,out);
            if(!rc){q9_close(fd);return 0;}
            if(rc!=-208){q9_close(fd);return rc;}
#endif
            uint32_t parameter=(uintptr_t)device;
            rc=q9_getstat(fd,0x0e,&parameter);
            if(rc<0){q9_close(fd);return rc;}
        }
        while((rc=q9_read(fd,record,32))==32) {
            char name[30];unsigned i;
            for(i=0;i<29;i++){name[i]=record[i]&127;if(!name[i] || (record[i]&128))break;}
            name[i<29?i+1:29]=0;
            uint32_t id=(uint32_t)record[29]<<16|(uint32_t)record[30]<<8|record[31];
            if(!strcmp(name,"."))self=id;
            if(!strcmp(name,".."))parent=id;
        }
        q9_close(fd);
        if(!self || !parent)return -225;
        if(self==parent) {
            unsigned n=strlen(device),m=strlen(suffix);
            if(n+m+2>256)return -225;
            out[0]='/';memcpy(out+1,device,n);memcpy(out+n+1,suffix,m+1);return 0;
        }
        if(length+3>=sizeof(relative))return -225;
        memcpy(relative+length,"/..",4);length+=3;
        fd=q9_open(relative,mode|0x81U);if(fd<0)return fd;
        int found=0;
        while((rc=q9_read(fd,record,32))==32) {
            uint32_t id=(uint32_t)record[29]<<16|(uint32_t)record[30]<<8|record[31];
            if(!record[0] || id!=self)continue;
            char name[30];unsigned n;
            for(n=0;n<29;n++){name[n]=record[n]&127;if(!name[n])break;if(record[n]&128){n++;break;}}
            name[n]=0;
            if(!strcmp(name,".") || !strcmp(name,".."))continue;
            unsigned m=strlen(suffix);
            if(n+m+2>sizeof(suffix)){q9_close(fd);return -225;}
            for(unsigned j=m+1;j;j--)suffix[j+n]=suffix[j-1];
            suffix[0]='/';memcpy(suffix+1,name,n);found=1;break;
        }
        q9_close(fd);if(!found)return -225;
    }
    return -225;
}
struct result { int64_t value; uint64_t extra; };
static struct result service4(unsigned int code,uint64_t a,uint64_t b,uint64_t c,uint64_t d)
{
    int64_t rc=-208; (void)d;
    switch(code) {
    case Q9A_I_OPEN: rc=q9_open((void *)(uintptr_t)a,(uint16_t)b);break;
    case Q9A_I_CREATE:
        rc=q9_create((void *)(uintptr_t)a,b,(c&7U)|(((c>>4)|(c>>8))&7U)<<3);break;
    case Q9A_I_CLOSE: rc=q9_close(a);break;
    case Q9A_I_READ: rc=q9_read(a,(void *)(uintptr_t)b,c);break;
    case Q9A_I_WRITE: rc=q9_write(a,(void *)(uintptr_t)b,c);break;
    case Q9A_I_SEEK: rc=q9_seek(a,b);break;
    case Q9A_I_DELETE: rc=q9_delete((void *)(uintptr_t)a,b);break;
    case Q9A_I_CHDIR: rc=q9_chgdir((void *)(uintptr_t)a,b);break;
    case Q9A_I_MAKDIR: rc=q9_makdir((void *)(uintptr_t)a,b,c);break;
    case Q9A_ALIAS: case Q9A_RDALST: {
        uint32_t block[10];
        pb(block,code==Q9A_ALIAS?Q9_IO_ALIAS:Q9_IO_RDALST);
        block[3]=a;block[4]=b;
        rc=-(int)q9rt_syscall(block);
        if(!rc && code==Q9A_RDALST) rc=block[4];
        break;
    }
    case Q9A_DIRECTORIES: {
        struct q9a_directories *paths=(void *)(uintptr_t)a;
        rc=directory_path(0,paths->data);
        if(!rc)rc=directory_path(4,paths->execution);
        break;
    }
    case Q9A_EXIT: q9_exit(a);break;
    case Q9A_I_WRITLN: rc=q9_writln(a,(void *)(uintptr_t)b,c);break;
    case Q9A_I_READLN: rc=q9_readln(a,(void *)(uintptr_t)b,c);break;
    case Q9A_LINK: {const void *head;rc=q9_link((void *)(uintptr_t)a,0,&head);break;}
    case Q9A_LOAD: rc=q9_load((void *)(uintptr_t)a,(uint32_t)b&255U);break;
    case Q9A_UNLOAD: {
        uint32_t block[10];pb(block,Q9_SVC_UNLOAD);block[3]=a;
        rc=-(int)q9rt_syscall(block);break;
    }
    case Q9A_STIME: {
        uint32_t block[10];pb(block,Q9_SVC_STIME);block[3]=a;
        rc=-(int)q9rt_syscall(block);break;
    }
    case Q9A_SLEEP: rc=q9_sleep(a);break;
    case Q9A_I_GETSTT:
        if(b==0)rc=q9_getstat(a,Q9A_SS_SCFOPT,(void *)(uintptr_t)c);
        else if (b == 2 || b == 5 || b == Q9A_SS_WSIZE) {
            uint32_t value = 0;
            rc = q9_getstat(a, b, &value);
            if (!rc) rc = value;
        }
        else rc=q9_getstat(a,b,(void *)(uintptr_t)c);
        break;
    case Q9A_I_SETSTT:
        if (b==Q9A_SS_PERR) { rc=q9_perr(a,*(const uint32_t *)(uintptr_t)c); break; }
        if(b==0) rc=q9_setstat(a,Q9A_SS_SCFOPT,(void *)(uintptr_t)c);
        else if(b==Q9A_SS_SIZE) {uint32_t size=c;rc=q9_setstat(a,b,&size);}
        else rc=q9_setstat(a,b,(void *)(uintptr_t)c);
        break;
    case Q9A_SRQMEM: {
        uint32_t block[10];pb(block,Q9_SVC_SRQMEM);block[4]=a;block[5]=b;
        rc=-(int)q9rt_syscall(block);
        if(!rc)return (struct result){block[3],block[4]};
        break;
    }
    case Q9A_SRTMEM: {
        uint32_t block[10];pb(block,Q9_SVC_SRTMEM);block[3]=a;block[4]=b;
        rc=-(int)q9rt_syscall(block);break;
    }
    case Q9A_MODULE: rc=module_at(a,(void *)(uintptr_t)b);break;
    case Q9A_PROCESS: rc=process_at(a,(void *)(uintptr_t)b);break;
    case Q9A_TIME: {
        struct q9a_time *t=(void *)(uintptr_t)a;t->usecs=0;rc=q9_time(&t->seconds,&t->ticks);break;
    }
    case Q9A_MEMORY: {
        Q9X_MemInfo info;rc=memory_map(0,0,&info);
        struct q9a_memory *m=(void *)(uintptr_t)a;m->total=info.total_bytes;m->free=info.free_bytes;m->largest=0;break;
    }
    case Q9A_MEMMAP: {
        uint32_t map[256]={0};rc=memory_map(map,sizeof(map),0);
        if(a>=128 || !map[(unsigned int)a*2+1])rc=-221;
        else {struct q9a_segment *s=(void *)(uintptr_t)b;s->address=map[(unsigned int)a*2];s->size=map[(unsigned int)a*2+1];}break;
    }
    case Q9A_MODULE_READ: {
        const struct q9a_module_read *r=(void *)(uintptr_t)a;struct q9a_module m;
        rc=module_at(r->index,&m);
        if(!rc) {if(r->offset>m.size || r->length>m.size-r->offset)rc=-225;
        else memcpy((void *)(uintptr_t)r->buffer,(void *)(uintptr_t)(m.address+r->offset),r->length);}break;
    }
    }
    return (struct result){rc,0};
}
static struct result service(unsigned int code,uint64_t a,uint64_t b)
{ return service4(code,a,b,0,0); }
static struct result service3(unsigned int code,uint64_t a,uint64_t b,uint64_t c)
{ return service4(code,a,b,c,0); }

/* Entry for programs sharing the native file/window service vocabulary. */
struct result q9_program_service(unsigned op,uint64_t a,uint64_t b,uint64_t c,uint64_t d)
{
    if(op==Q9A_TICKS) {
        uint32_t seconds,ticks;
        int rc=q9_time(&seconds,&ticks);
        if(rc<0)return (struct result){rc,0};
        return (struct result){(uint32_t)(seconds*100U+(ticks&65535U)),0};
    }
    if(op==Q9A_I_GETSTT && (b==Q9A_SS_READY ||
        b==Q9A_SS_SND_MASTER || b==Q9A_SS_SND_FORMAT || b==Q9A_SS_SND_VOLUME ||
        b==Q9A_SS_SND_OUTPUTS || b==Q9A_SS_SND_CONNECTED || b==Q9A_SS_SND_OUTPUT ||
        b==Q9A_SS_SND_SPACE || b==Q9A_SS_SND_PENDING)) {
        uint32_t value=0;
        int rc=q9_getstat(a,b,&value);
        return (struct result){rc<0?(int64_t)rc:(int64_t)value,0};
    }
    return service4(op,a,b,c,d);
}

#include "line_io.h"
