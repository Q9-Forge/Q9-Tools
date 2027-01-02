/* Native recursive traversal; deletion remains a typed I$Delete operation. */
#include <sg_codes.h>
#include "../../include/q9_error.h"
#define DELDIR_DEPTH 24U
#include "../../include/q9_tool_abi.h"
#if Q9_TOOL_PARAMBLOCK
extern void *q9e_tool_storage(void);
#define deldir_quit (*(int *)q9e_tool_storage())
#else
static int deldir_quit;
#endif
static int deldir_error(const char *name, error_code error)
{
    Q9_REPORTF(error, "unable to remove '%s' - ", name);
    return 1;
}
#define DELDIR_CLASSIC_RECORD 32U    /* OS-9: the last name character has bit 7 set */
#define DELDIR_CLASSIC_NAME   29U
#define DELDIR_CLASSIC_DIR    0x80U  /* directory bit in byte 0 of an OS-9 file descriptor */
#define DELDIR_OS9K_RECORD    64U    /* OS-9000: a zero byte ends the name */
#define DELDIR_OS9K_NAME      43U
#define DELDIR_OS9K_ID        60U    /* little-endian descriptor address */
#define DELDIR_OS9K_FLAGS     8U
#define DELDIR_OS9K_DIR       0x8000U    /* directory bit in the flags */
#define DELDIR_NAME_MAX       (DELDIR_OS9K_NAME+1U)
/* An OS-9000 file descriptor starts with this mark, an OS-9 one with the attributes. */
static int deldir_os9k(const unsigned char *fd)
{
    return fd[0]==0xfdU && fd[1]==0xb0U && fd[2]==0xb0U && fd[3]==0xfdU;
}
static int deldir_is_directory(const unsigned char *fd)
{
    if (!deldir_os9k(fd)) return (fd[0]&DELDIR_CLASSIC_DIR)!=0;
    return ((fd[DELDIR_OS9K_FLAGS] | (u_int32)fd[DELDIR_OS9K_FLAGS+1U]<<8) & DELDIR_OS9K_DIR)!=0;
}
/* Reject a full name field because a longer host name may have been truncated to
   another real entry's spelling. */
static int deldir_record(path_id path, int os9k, char name[DELDIR_NAME_MAX], u_int32 *id, error_code *failure)
{
    unsigned char raw[DELDIR_OS9K_RECORD]; u_int32 used=0, size=os9k?DELDIR_OS9K_RECORD:DELDIR_CLASSIC_RECORD;
    *failure=225;
    while (used<size) {
        u_int32 count=size-used; error_code error=_os_read(path,raw+used,&count);
        if (error==211 && !used && !count) return 0;
        if (error) { if (error!=211) *failure=error; return -1; }
        if (!count || count>size-used) return -1;
        used+=count;
    }
    if (!raw[0]) { name[0]=0; return 1; }
    unsigned int i;
    if (os9k) {
        for (i=0;i<DELDIR_OS9K_NAME && raw[i];i++) {
            if (raw[i]<32 || raw[i]==127 || raw[i]=='/') return -1;
            name[i]=(char)raw[i];
        }
        if (raw[i]) return -1;
        name[i]=0;
        *id=(u_int32)raw[DELDIR_OS9K_ID+3U]<<24 | (u_int32)raw[DELDIR_OS9K_ID+2U]<<16 |
            (u_int32)raw[DELDIR_OS9K_ID+1U]<<8 | raw[DELDIR_OS9K_ID];
    } else {
        for (i=0;i<DELDIR_CLASSIC_NAME;i++) {
            unsigned char c=raw[i]&127U;
            if (c<32 || c==127 || c=='/') return -1;
            name[i]=(char)c;
            if (raw[i]&128U) break;
        }
        if (i>=DELDIR_CLASSIC_NAME-1U) return -1;
        name[i+1]=0;
        for (unsigned int pad=i+1;pad<DELDIR_CLASSIC_NAME;pad++) if (raw[pad]) return -1;
        *id=(u_int32)raw[29]<<16 | (u_int32)raw[30]<<8 | raw[31];
    }
    if (!strcmp(name,".") || !strcmp(name,"..")) name[0]=0;
    else {
        int dots=1; for (const char *p=name;*p;p++) if (*p!='.') dots=0;
        if (dots) return -1; /* Multi-dot paths have parent semantics. */
    }
    return 1;
}
static error_code deldir_open(const char *name, path_id *path, int *os9k)
{
    error_code error=_os_open(name,FAM_READ|FAM_DIR,path);
    if (error) return error;
    unsigned char fd[256]; error=_os_gs_fd(*path,fd);
    if (!error && !deldir_is_directory(fd)) error=214; /* Includes directory symlinks. */
    if (error) _os_close(*path);
    else *os9k=deldir_os9k(fd);
    return error;
}
static int deldir_tree(const char *name, unsigned int depth, int listing)
{
    if (depth>=DELDIR_DEPTH) return deldir_error(name,225);
    path_id path; int os9k=0; error_code error=deldir_open(name,&path,&os9k);
    if (error) return deldir_error(name,error);
    int failed=0;
    for (;;) {
        char child[DELDIR_NAME_MAX], full[256]; u_int32 id=0;
        error_code read_error=0;
        int record=deldir_record(path,os9k,child,&id,&read_error);
        if (!record) break;
        if (record<0) { failed=deldir_error(name,read_error); break; }
        if (!child[0]) continue;
        unsigned char fd[256]; error=_os_gs_fdinf(path,id,fd);
        if (error) { failed=deldir_error(child,error); break; }
        int directory=deldir_is_directory(fd);
        if (listing) { printf("%s%s\015",child,directory?"/":""); continue; }
        if (strlen(name)+strlen(child)+2>sizeof(full)) { failed=deldir_error(child,215); break; }
        strcpy(full,name); size_t end=strlen(full); full[end++]='/'; strcpy(full+end,child);
        if (directory) failed=deldir_tree(full,depth+1,0);
        else { error=_os_delete(full,0); if (error) failed=deldir_error(full,error); }
        if (failed) break;
        /* Removing a child can change directory record IDs and scan positions.
         * Start a fresh scan before looking up the next child's descriptor. */
        error=_os_seek(path,0);
        if (error) { failed=deldir_error(name,error); break; }
    }
    error=_os_close(path);
    if (error && !failed) failed=deldir_error(name,error);
    if (!listing && !failed) {
        error=_os_delete(name,FAM_DIR);
        if (error) failed=deldir_error(name,error);
    }
    return failed;
}
static int delete_one(const char *name, int execution)
{
    struct q9_directory_paths original,resolved;
    if (q9_get_directories(&original)) return deldir_error(name,225);
    path_id check;
    error_code error=_os_open(name,FAM_READ|FAM_DIR|(execution?FAM_EXEC:0),&check);
    if (error) return deldir_error(name,error);
    unsigned char fd[256]; error=_os_gs_fd(check,fd);
    if (!error && !deldir_is_directory(fd)) error=214;
    error_code closed=_os_close(check);
    if (error || closed) return deldir_error(name,error?error:closed);
    error=_os_chgdir(name,execution?FAM_EXEC:0);
    if (error) return deldir_error(name,error);
    error=q9_get_directories(&resolved);
    closed=_os_chgdir(execution?original.execution:original.data,execution?FAM_EXEC:0);
    if (error || closed) return deldir_error(name,error?error:closed);
    const char *target=execution?resolved.execution:resolved.data;
    if (!strchr(target+1,'/')) return deldir_error(name,214); /* Device root. */
    printf("Deleting directory: %s\015",name);
    for (;;) {
        char answer[16];
        fputs("Delete, List, or Quit (d, l, or q) ? ",stdout);
        if (!fgets(answer,sizeof(answer),stdin) || answer[0]=='q' || answer[0]=='Q') { deldir_quit=1; return 0; }
        if (answer[0]=='l' || answer[0]=='L') { if (deldir_tree(target,0,1)) return 1; continue; }
        if (answer[0]=='d' || answer[0]=='D') break;
    }
    if (deldir_tree(target,0,0)) return 1;
    printf("Removed directory: %s\015",name); return 0;
}
