//-------------------------------------------------------------------------------------------------
// File:         debug.c
//
// Description:  Interactive debugger for ARM64 Q9-System user processes.
// Owner:        cla / afoe
// Version:      0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-05| 0.11| Add coding-rule headers and fixed-width integer formatting                 | luc
//---------+-----+--------------------------------------------------------------------------+------

#include "../../include/q9_tool_abi.h"
#include <stdio.h>
#include "../../include/q9_error.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <debug.h>

#if Q9_TOOL_PARAMBLOCK
extern void *q9e_tool_storage(void);
struct debug_storage { unsigned int target_id; uint64_t entry_address; struct q9a_debug_status status; };
#define debug_target (((struct debug_storage *)q9e_tool_storage())->target_id)
#define debug_entry (((struct debug_storage *)q9e_tool_storage())->entry_address)
#define debug_state (((struct debug_storage *)q9e_tool_storage())->status)
#else
static unsigned int debug_target;
static uint64_t debug_entry;
static struct q9a_debug_status debug_state;
#endif

//-------------------------------------------------------------------------------------------------
// Function:     request
// Description:  Send one debugger request to the Q9-System.
// Parameter:    unsigned int op                      operation code
//               uint64_t address                     target address or operation argument
//               void *buffer                         transfer buffer
//               uint64_t length                      transfer length
//               uint64_t value                       operation value
// Return:       int64_t                               result or negative error
//-------------------------------------------------------------------------------------------------
static int64_t request(unsigned int op,uint64_t address,void *buffer,uint64_t length,uint64_t value)
{
    struct q9a_debug_request r={op,debug_target,address,(uintptr_t)buffer,length,value};
    return q9_debug(&r);
}
//-------------------------------------------------------------------------------------------------
// Function:     snapshot
// Description:  Refresh the cached target status.
// Parameter:    void                                  no parameter
// Return:       int                                   nonzero when the request fails
//-------------------------------------------------------------------------------------------------
static int snapshot(void)
{ return request(Q9DBG_STATUS,0,&debug_state,sizeof(debug_state),0)<0; }
//-------------------------------------------------------------------------------------------------
// Function:     failure
// Description:  Print a debugger error result.
// Parameter:    int64_t status                        negative error code
// Return:       void                                  no return
//-------------------------------------------------------------------------------------------------
static void failure(int64_t status) { Q9_REPORT((unsigned int)-status, "debug - "); }
//-------------------------------------------------------------------------------------------------
// Function:     usage
// Description:  Print available debugger commands.
// Parameter:    void                                  no parameter
// Return:       void                                  no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage: debug program [arguments]\015",stdout);
    fputs("Launch an ARM64 user process stopped at entry.\015",stdout);
    fputs("r [x0..x30|sp|pc [value]]  registers / set one register\015",stdout);
    fputs("d [address [bytes]]       dump memory (default: pc, 64 bytes)\015",stdout);
    fputs("e address byte [...]     edit private memory\015",stdout);
    fputs("l [address [count]]       list ARM64 instructions\015",stdout);
    fputs("b [address]              list / set hardware breakpoints\015",stdout);
    fputs("c [address]              clear one / all breakpoints\015",stdout);
    fputs("t [count]                single-step (default: 1)\015",stdout);
    fputs("g [address]              continue; wait up to one second\015",stdout);
    fputs("p                        pause the target\015",stdout);
    fputs("w                        wait up to one second for a stop\015",stdout);
    fputs("q                        terminate target and quit\015",stdout);
    fputs("?                        this help\015",stdout);
    fputs("Hex numbers; 0x/$ prefixes accepted. Addresses: pc, sp, entry, code, data, xN, with +/- offsets.\015",stdout);
    fputs("No kernel debugging, symbols, watchpoints or attach-to-PID in this version.\015",stdout);
}
//-------------------------------------------------------------------------------------------------
// Function:     reg_number
// Description:  Convert a register name into its register index.
// Parameter:    const char *s                         register name
// Return:       int                                   index or -1 when invalid
//-------------------------------------------------------------------------------------------------
static int reg_number(const char *s)
{
    if(!strcmp(s,"sp")) return 31;
    if(!strcmp(s,"pc")) return 32;
    if(*s++!='x' || !*s) return -1;
    char *end;uint64_t n=(uint64_t)strtoul(s,&end,10);
    return !*end && n<31?(int)n:-1;
}
//-------------------------------------------------------------------------------------------------
// Function:     number
// Description:  Parse a hexadecimal integer.
// Parameter:    const char *s                         input text
//               uint64_t *value                       parsed value
// Return:       int                                   nonzero when valid
//-------------------------------------------------------------------------------------------------
static int number(const char *s,uint64_t *value)
{
    if(*s=='$') s++;
    if(!*s || *s=='-' || *s=='+') return 0;
    char *end;*value=(uint64_t)strtoul(s,&end,16);return !*end;
}
//-------------------------------------------------------------------------------------------------
// Function:     address
// Description:  Resolve a register, symbol or hexadecimal address with an offset.
// Parameter:    const char *text                       address expression
//               uint64_t *value                        resolved address
// Return:       int                                    nonzero when valid
//-------------------------------------------------------------------------------------------------
static int address(const char *text,uint64_t *value)
{
    char atom[64];unsigned n=0;
    while(text[n] && text[n]!='+' && text[n]!='-') { if(n==sizeof(atom)-1) return 0;atom[n]=text[n];n++; }
    atom[n]=0;
    int reg=reg_number(atom);
    if(reg>=0) *value=reg==31?debug_state.registers.sp:reg==32?debug_state.registers.pc:debug_state.registers.x[reg];
    else if(!strcmp(atom,".")) *value=debug_state.registers.pc;
    else if(!strcmp(atom,"entry")) *value=debug_entry;
    else if(!strcmp(atom,"code")) *value=debug_state.image;
    else if(!strcmp(atom,"data")) *value=debug_state.data;
    else if(!number(atom,value)) return 0;
    if(text[n]) {
        uint64_t offset;
        if(!number(text+n+1,&offset)) return 0;
        if(text[n]=='+') { if(offset>UINT64_MAX-*value) return 0;*value+=offset; }
        else { if(offset>*value) return 0;*value-=offset; }
    }
    return 1;
}
//-------------------------------------------------------------------------------------------------
// Function:     location
// Description:  Print the current target stop or running state.
// Parameter:    void                                  no parameter
// Return:       void                                  no return
//-------------------------------------------------------------------------------------------------
static void location(void)
{
    if(debug_state.state==Q9A_ZOMBIE) { printf("Target exited status %u\015",(unsigned int)debug_state.status);return; }
    if(!debug_state.stopped) { fputs("Running (p pauses; w waits).\015",stdout);return; }
    const char *reason=debug_state.reason==Q9DBG_ENTRY?"Entry":debug_state.reason==Q9DBG_BREAKPOINT?"Breakpoint":
        debug_state.reason==Q9DBG_STEPPED?"Step":debug_state.reason==Q9DBG_FAULT?"Fault":"Paused";
    printf("%s PC=$%016" PRIX64 "\015",reason,debug_state.registers.pc);
    if(debug_state.reason==Q9DBG_FAULT) printf("ESR=$%016" PRIX64 " FAR=$%016" PRIX64 "\015",debug_state.syndrome,debug_state.far);
}
//-------------------------------------------------------------------------------------------------
// Function:     registers
// Description:  Print all target registers.
// Parameter:    void                                  no parameter
// Return:       void                                  no return
//-------------------------------------------------------------------------------------------------
static void registers(void)
{
    for(unsigned i=0;i<31;i++) printf("x%-2u=$%016" PRIX64 "%s",i,debug_state.registers.x[i],i%3==2 || i==30?"\015":" ");
    printf("sp =$%016" PRIX64 " pc =$%016" PRIX64 "\015pstate=$%016" PRIX64 "\015",debug_state.registers.sp,
        debug_state.registers.pc,debug_state.registers.pstate);
}
//-------------------------------------------------------------------------------------------------
// Function:     signed_bits
// Description:  Sign-extend a selected number of low-order bits.
// Parameter:    uint32_t value                         source bits
//               unsigned bits                          width to sign-extend
// Return:       int64_t                                signed result
//-------------------------------------------------------------------------------------------------
static int64_t signed_bits(uint32_t value,unsigned bits)
{ uint64_t sign=UINT64_C(1)<<(bits-1);return (int64_t)(((uint64_t)value^sign)-sign); }
//-------------------------------------------------------------------------------------------------
// Function:     instruction
// Description:  Print an instruction word and decode common ARM64 operations.
// Parameter:    uint64_t pc                            instruction address
//               uint32_t w                             instruction word
// Return:       void                                  no return
//-------------------------------------------------------------------------------------------------
static void instruction(uint64_t pc,unsigned int w)
{
    printf("$%016" PRIX64 "  %08X  ",pc,w);
    if(w==0xd503201f) fputs("nop",stdout);
    else if((w&0xfffffc1f)==0xd65f0000) printf("ret x%u",(w>>5)&31);
    else if((w&0xfffffc1f)==0xd61f0000) printf("br x%u",(w>>5)&31);
    else if((w&0xfffffc1f)==0xd63f0000) printf("blr x%u",(w>>5)&31);
    else if((w&0xffe0001f)==0xd4000001) printf("svc #$%X",(w>>5)&65535);
    else if((w&0xffe0001f)==0xd4200000) printf("brk #$%X",(w>>5)&65535);
    else if((w&0x7c000000)==0x14000000) printf("%s $%016" PRIX64 "",w&0x80000000?"bl":"b",pc+signed_bits(w&0x3ffffff,26)*4);
    else if((w&0xff000010)==0x54000000) {
        static const char names[16][3]={"eq","ne","cs","cc","mi","pl","vs","vc","hi","ls","ge","lt","gt","le","al","nv"};
        printf("b.%s $%016" PRIX64 "",names[w&15],pc+signed_bits((w>>5)&0x7ffff,19)*4);
    } else if((w&0x7e000000)==0x34000000) printf("%s %c%u, $%016" PRIX64 "",w&0x1000000?"cbnz":"cbz",w&0x80000000?'x':'w',w&31,pc+signed_bits((w>>5)&0x7ffff,19)*4);
    else if((w&0x7f800000)==0x52800000 || (w&0x7f800000)==0x72800000 || (w&0x7f800000)==0x12800000)
        printf("%s %c%u, #$%X, lsl #%u",(w&0x60000000)==0x60000000?"movk":(w&0x60000000)==0?"movn":"movz",w&0x80000000?'x':'w',w&31,(w>>5)&65535,((w>>21)&3)*16);
    else if((w&0x7fe0ffe0)==0x2a0003e0) printf("mov %c%u, %c%u",w&0x80000000?'x':'w',w&31,w&0x80000000?'x':'w',(w>>16)&31);
    else if((w&0x1f000000)==0x11000000) printf("%s%s %c%u, %c%u, #$%X",w&0x40000000?"sub":"add",w&0x20000000?"s":"",w&0x80000000?'x':'w',w&31,w&0x80000000?'x':'w',(w>>5)&31,((w>>10)&4095)<<(w&0x400000?12:0));
    else if((w&0x9f000000)==0x90000000 || (w&0x9f000000)==0x10000000) {
        int page=(w&0x80000000)!=0;int64_t imm=signed_bits(((w>>5)&0x7ffff)*4+((w>>29)&3),21);
        printf("%s x%u, $%016" PRIX64 "",page?"adrp":"adr",w&31,(page?(pc&~UINT64_C(4095)):pc)+imm*(page?4096:1));
    } else fputs(".word",stdout);
    putchar('\015');
}
/* Return 1 when the target exited, 0 for a stop or bounded wait timeout. */
//-------------------------------------------------------------------------------------------------
// Function:     wait_stop
// Description:  Poll for an exit or stop, with a bounded wait.
// Parameter:    void                                  no parameter
// Return:       int                                   nonzero when the target exited
//-------------------------------------------------------------------------------------------------
static int wait_stop(void)
{
    for(unsigned i=0;i<100;i++) {
        if(snapshot()) return 0;
        if(debug_state.stopped || debug_state.state==Q9A_ZOMBIE) { location();return debug_state.state==Q9A_ZOMBIE; }
        u_int32 ticks=2;_os_sleep(&ticks);
    }
    if(!snapshot()) location();
    return 0;
}
//-------------------------------------------------------------------------------------------------
// Function:     terminate
// Description:  Stop and reap the debugger's target process.
// Parameter:    void                                  no parameter
// Return:       void                                  no return
//-------------------------------------------------------------------------------------------------
static void terminate(void)
{ (void)request(Q9DBG_KILL,0,0,0,0);(void)q9_debug_reap(debug_target); }
//-------------------------------------------------------------------------------------------------
// Function:     main
// Description:  Parse arguments and run the interactive debugger.
// Parameter:    int argc                              argument count
//               char **argv                           argument strings
// Return:       int                                   process status
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv)
{
    if(argc<2 || !strcmp(argv[1],"-?")) { usage();return argc<2?1:0; }
    char parameters[4097];size_t used=0;
    for(int i=2;i<argc;i++) {
        if(used) parameters[used++]=' ';
        if(used+2>=sizeof(parameters)) return 1;
        parameters[used++]='"';
        for(const char *p=argv[i];*p;p++) {
            if(used+3>=sizeof(parameters)) return 1;
            if(*p=='"' || *p=='\\') parameters[used++]='\\';
            parameters[used++]=*p;
        }
        parameters[used++]='"';
    }
    parameters[used]=0;
    struct q9a_debug_request launch={Q9DBG_SPAWN,0,(uintptr_t)argv[1],(uintptr_t)parameters,used,0};
    int64_t pid=q9_debug(&launch);
    if(pid<=0) { failure(pid);return 1; }
    debug_target=(unsigned int)pid;
    if(snapshot()) { terminate();return 1; }
    debug_entry=debug_state.registers.pc;
    printf("Debugging %s, process %u\015",argv[1],debug_target);location();
    for(;;) {
        char line[256],*words[20];unsigned n=0;
        fputs("debug> ",stdout);
        if(q9_debug_readline(line,sizeof(line))<=0) break;
        char *p=line;
        while(*p && n<20) {
            while(*p==' ' || *p=='\t' || *p=='\r' || *p=='\n') p++;
            if(!*p) break;
            words[n++]=p;
            while(*p && *p!=' ' && *p!='\t' && *p!='\r' && *p!='\n') p++;
            if(*p) *p++=0;
        }
        if(!n) continue;
        if(!strcmp(words[0],"q")) break;
        if(!strcmp(words[0],"?")) { usage();continue; }
        if(snapshot()) { fputs("Target unavailable.\015",stderr);break; }
        if(debug_state.state==Q9A_ZOMBIE) { location();(void)q9_debug_reap(debug_target);return 0; }
        uint64_t at=debug_state.registers.pc,count=64;
        int64_t result=0;
        if(!strcmp(words[0],"r")) {
            if(n==1) registers();
            else {
                int reg=reg_number(words[1]);uint64_t value;
                if(reg<0 || (n>2 && !address(words[2],&value))) result=-225;
                else if(n>2) result=request(Q9DBG_REGISTER,(unsigned)reg,0,0,value);
                else printf("%s=$%016" PRIX64 "\015",words[1],reg==31?debug_state.registers.sp:reg==32?debug_state.registers.pc:debug_state.registers.x[reg]);
            }
        } else if(!strcmp(words[0],"d") || !strcmp(words[0],"l")) {
            int code=*words[0]=='l';unsigned char bytes[256];count=code?8:64;
            if((n>1 && !address(words[1],&at)) || (n>2 && !number(words[2],&count)) || !count || count>(code?64:256) || (code && (at&3))) result=-225;
            else {
                if(code) count*=4;
                result=request(Q9DBG_READ,at,bytes,count,0);
                if(!result) for(unsigned i=0;i<count;) {
                    if(code) { uint32_t w=(uint32_t)bytes[i]|(uint32_t)bytes[i+1]<<8|(uint32_t)bytes[i+2]<<16|(uint32_t)bytes[i+3]<<24;instruction(at+i,w);i+=4; }
                    else {
                        printf("$%016" PRIX64 ":",at+i);
                        for(unsigned k=0;k<16 && i<count;k++,i++) printf(" %02X",bytes[i]);
                        putchar('\015');
                    }
                }
            }
        } else if(!strcmp(words[0],"e")) {
            unsigned char bytes[18];
            if(n<3 || !address(words[1],&at)) result=-225;
            else { for(unsigned i=2;i<n;i++) { uint64_t v;if(!number(words[i],&v) || v>255) { result=-225;break; }bytes[i-2]=(unsigned char)v; }
                if(!result) result=request(Q9DBG_WRITE,at,bytes,n-2,0); }
        } else if(!strcmp(words[0],"b") || !strcmp(words[0],"c")) {
            if(n==1 && *words[0]=='b') { for(unsigned i=0;i<Q9A_DEBUG_BREAKPOINTS;i++) if(debug_state.breakpoints[i]) printf("%u: $%016" PRIX64 "\015",i,debug_state.breakpoints[i]); }
            else if(n>1 && !address(words[1],&at)) result=-225;
            else result=request(*words[0]=='b'?Q9DBG_BREAK:Q9DBG_CLEAR,n>1?at:0,0,0,0);
        } else if(!strcmp(words[0],"p")) {
            result=request(Q9DBG_PAUSE,0,0,0,0);if(!result && !snapshot()) location();
        } else if(!strcmp(words[0],"w")) { if(wait_stop()) { (void)q9_debug_reap(debug_target);return 0; } }
        else if(!strcmp(words[0],"g") || !strcmp(words[0],"t")) {
            int step=*words[0]=='t';count=1;
            if(step && n>1 && (!number(words[1],&count) || !count || count>1000)) result=-225;
            else if(!step && n>1) { if(!address(words[1],&at)) result=-225;else result=request(Q9DBG_REGISTER,32,0,0,at); }
            if(!result) for(uint64_t i=0;i<count;i++) {
                result=request(step?Q9DBG_STEP:Q9DBG_CONTINUE,0,0,0,0);
                if(result) break;
                if(wait_stop()) { (void)q9_debug_reap(debug_target);return 0; }
                if(!debug_state.stopped || debug_state.reason==Q9DBG_FAULT) break;
            }
        } else fputs("Unknown command; ? lists commands.\015",stderr);
        if(result<0) failure(result);
    }
    terminate();fputs("Target terminated.\015",stdout);return 0;
}
