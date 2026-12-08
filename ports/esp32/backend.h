/* Translate the shared runtime's snapshot requests to Q9's parameter-block ABI.
 * Q9A_* identifiers here are internal adapter requests, never Xtensa syscalls. */
#define q9_gblkmp q9_native_gblkmp
#include "q9rt_x86.h"
#undef q9_gblkmp
#include "q9x86_svcnum.h"
#include "q9x86_mdnode.h"
#include "q9x86_osproc.h"
#include "q9module_x86.h"
static struct q9_runtime_state *q9e_state(void)
{
    struct q9_runtime_state *p;
    __asm__("mov %0,a12" : "=a"(p));
    return p;
}
void *q9e_tool_storage(void) { return (unsigned char *)q9e_state()+256; }
static uint32_t word(const void *data, unsigned int offset)
{
    const unsigned char *p=(const unsigned char *)data+offset;
    return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static uint16_t half(const void *data, unsigned int offset)
{ return (uint16_t)word(data,offset); }
static void pb(uint32_t *b, uint16_t code)
{ memset(b,0,40); b[0]=code|0x10000U; b[2]=40; }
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
static int process_at(unsigned int index, struct q9a_process *out)
{
    uint32_t table[10], bytes=sizeof(table), found=0;
    if(q9_gprdbt(table,&bytes)<0)return -225;
    for(unsigned int pid=1;pid<=table[0] && pid<10;pid++) {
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
        out->preemptions=out->age_ticks=out->read_bytes=out->written_bytes=UINT64_MAX;
        for(unsigned int i=0;i<31 && name[i];i++)out->name[i]=name[i];
        return 0;
    }
    return -221;
}
static int options_get(unsigned int path, scf_path_opts *p)
{
    unsigned char raw[32]; int rc=q9_getstat(path,0,raw); if(rc<0)return rc;
    memset(p,0,sizeof(*p)); p->pd_optsize=sizeof(*p);
    p->pd_case=raw[1];p->pd_backsp=raw[2];p->pd_delete=raw[3];p->pd_echo=raw[4];p->pd_alf=raw[5];
    p->pd_nulls=raw[6];p->pd_pause=raw[7];p->pd_page=raw[8];p->pd_bspch=raw[12];p->pd_eorch=raw[14];p->pd_eofch=raw[15];
    unsigned int keys[]={raw[12],raw[13],raw[14],raw[15]};
    unsigned int codes[]={Q9A_EDIT_DELCHRL,Q9A_EDIT_DELINE,Q9A_EDIT_ENDOREC,Q9A_EDIT_ENDOFILE};
    for(unsigned int i=0;i<4;i++)if(keys[i] && (keys[i]<=31 || keys[i]==127)) {
        unsigned int at=keys[i]==127?31:keys[i]-1;
        p->pd_inmap[at].type=Q9A_MAP_EDIT;p->pd_inmap[at].func_code=codes[i];
    }
    return 0;
}
static int options_set(unsigned int path,const scf_path_opts *p)
{
    unsigned char raw[32];int rc=q9_getstat(path,0,raw);if(rc<0)return rc;
    if(p->pd_pause || p->pd_nulls || p->pd_bellch || p->pd_page || p->pd_delete || p->pd_eorch!=raw[14])return -225;
    raw[1]=p->pd_case;raw[2]=p->pd_backsp;raw[3]=p->pd_delete;raw[4]=p->pd_echo;raw[5]=p->pd_alf;
    raw[8]=p->pd_page;raw[12]=p->pd_bspch;raw[15]=p->pd_eofch;
    for(unsigned int i=0;i<32;i++)if(p->pd_inmap[i].type==Q9A_MAP_EDIT) {
        unsigned int code=p->pd_inmap[i].func_code;
        if(code==Q9A_EDIT_DELCHRL)raw[12]=i==31?127:i+1;
        else if(code==Q9A_EDIT_DELINE)raw[13]=i==31?127:i+1;
    }
    return q9_setstat(path,0,raw);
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
    case Q9A_SLEEP: rc=q9_sleep(a);break;
    case Q9A_I_GETSTT:
        if(b==0)rc=options_get(a,(void *)(uintptr_t)c);
        else if(b==2 || b==5) { uint32_t v=0;rc=q9_getstat(a,b,&v);if(!rc)rc=v; }
        else rc=q9_getstat(a,b,(void *)(uintptr_t)c);
        break;
    case Q9A_I_SETSTT:
        if(b==0) rc=options_set(a,(void *)(uintptr_t)c);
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
