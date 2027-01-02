/* Native IOMan directory reader. Legacy RFM entries contain 29-byte names
 * and opaque 24-bit IDs; IDs are never treated as physical disk sectors. */
#include <stdlib.h>
#include <string.h>
#include <modes.h>
#include <sg_codes.h>
#define DIR_CAPACITY 512U   /* entries without extra memory, larger directories use the heap */
struct native_entry { char name[44]; u_int32 id; };
#include "../../include/q9_tool_abi.h"
#if Q9_TOOL_PARAMBLOCK || defined(Q9_TOOL_PRIVATE_BYTES)
/* Private scratch space supplied by the command runtime. */
#ifdef Q9_TOOL_PRIVATE_BYTES
_Static_assert(sizeof(struct native_entry)*DIR_CAPACITY<=Q9_TOOL_PRIVATE_BYTES,"directory storage");
#endif
extern void *q9e_tool_storage(void);
#define first_entries ((struct native_entry *)q9e_tool_storage())
#else
static struct native_entry first_entries[DIR_CAPACITY];
#endif
struct native_dir_options { int all, plain, sorted, extended, mark, execution, recursive, max_depth; };
#define DIR_SECS_PER_DAY     86400UL
#define DIR_SECS_PER_HOUR    3600UL
#define DIR_SECS_PER_MIN     60UL
#define DIR_DAYS_0000_1970   719468L    /* days from 0000-03-01 to 1970-01-01 */
#define DIR_DAYS_PER_ERA     146097L    /* 400 Gregorian years */
#define DIR_OS9K_FD_MTIME    32U        /* OS-9000 fd_mtime: u32 LE seconds since 1970 */
/* Print an OS-9000 time stamp as YY/MM/DD HHMM (UTC), without static data. */
static void dir_os9k_date(const unsigned char *fd)
{
    unsigned long t=(unsigned long)fd[DIR_OS9K_FD_MTIME] | (unsigned long)fd[DIR_OS9K_FD_MTIME+1]<<8 |
                    (unsigned long)fd[DIR_OS9K_FD_MTIME+2]<<16 | (unsigned long)fd[DIR_OS9K_FD_MTIME+3]<<24;
    unsigned long rest=t%DIR_SECS_PER_DAY, doe, yoe, doy, mp, day, month;
    long z=(long)(t/DIR_SECS_PER_DAY)+DIR_DAYS_0000_1970, era=z/DIR_DAYS_PER_ERA, year;
    if(!t) { fputs("--/--/-- ---- ",stdout); return; }
    doe=(unsigned long)(z-era*DIR_DAYS_PER_ERA);                  /* day of the era */
    yoe=(doe-doe/1460UL+doe/36524UL-doe/146096UL)/365UL;          /* year of the era */
    doy=doe-(365UL*yoe+yoe/4UL-yoe/100UL);                        /* day of the year from March */
    mp=(5UL*doy+2UL)/153UL;
    day=doy-(153UL*mp+2UL)/5UL+1UL;
    month=mp<10UL ? mp+3UL : mp-9UL;
    year=(long)yoe+era*400L+(month<=2UL ? 1L : 0L);
    printf("%02u/%02u/%02u %02u%02u ",(unsigned int)(year%100L),(unsigned int)month,(unsigned int)day,
           (unsigned int)(rest/DIR_SECS_PER_HOUR),(unsigned int)(rest/DIR_SECS_PER_MIN%DIR_SECS_PER_MIN));
}
static void dir_usage(void)
{
    fputs("Usage: dir [-ausedrx] [-r=<num>] [directory ...]\015",stdout);
    fputs("Default: current data directory; -x selects execution directory\015",stdout);
    fputs("-a include dot names; -u full paths; -s directory order\015",stdout);
    fputs("-e details; -d mark directories; -r[=<num>] recursive; -? help\015",stdout);
}
static int directory_record(path_id path, unsigned char *record, unsigned int size)
{
    unsigned int used=0;
    while (used<size) {
        u_int32 count=size-used;
        error_code error=_os_read(path,record+used,&count);
        if(error==211 && !count) return used ? -1 : 0;
        if(error || !count || count>size-used) return -1;
        used+=count;
    }
    return 1;
}
static void dir_attributes(unsigned char flags, char out[9])
{
    const char *letters="dsewrewr";
    for(unsigned int i=0;i<8;i++) out[i]=flags&(0x80U>>i) ? letters[i] : '-';
    out[8]=0;
}
/* Screen columns of a name: the following bytes of a UTF-8 character take none. */
static unsigned int dir_columns(const char *name)
{
    unsigned int columns=0;
    for(;*name;name++) if(((unsigned char)*name&0xc0U)!=0x80U) columns++;
    return columns;
}
static int native_list_file(const char *name, path_id path, const struct native_dir_options *options)
{
    if (options->extended) {
        unsigned char fd[256];
        int os9000 = 0;
        char attr[9];
        unsigned char bits = 0;
        unsigned long size = 0;

        if (_os_gs_fd(path, fd) == 0) {
            os9000 = fd[0] == 0xfd && fd[1] == 0xb0 && fd[2] == 0xb0 && fd[3] == 0xfd;
            bits = fd[0];
            if (os9000) {
                unsigned int flags = (unsigned int)fd[8] | (unsigned int)fd[9] << 8;
                bits = (flags & 4U ? 0x20U : 0U) | (flags & 2U ? 0x10U : 0U) | (flags & 1U ? 8U : 0U) |
                       (flags & 0x400U ? 4U : 0U) | (flags & 0x200U ? 2U : 0U) | (flags & 0x100U ? 1U : 0U);
            }
            dir_attributes(bits, attr);
            size = os9000
                ? (unsigned long)fd[20] | (unsigned long)fd[21] << 8 | (unsigned long)fd[22] << 16 | (unsigned long)fd[23] << 24
                : (unsigned long)fd[9] << 24 | (unsigned long)fd[10] << 16 | (unsigned long)fd[11] << 8 | fd[12];
            if (os9000) printf("%3u.%-3u ", (unsigned int)fd[14] | (unsigned int)fd[15] << 8, (unsigned int)fd[16] | (unsigned int)fd[17] << 8);
            else printf("%3u.%-3u ", fd[1], fd[2]);
            if (os9000) dir_os9k_date(fd);
            else if (fd[4] >= 1 && fd[4] <= 12 && fd[5] >= 1 && fd[5] <= 31 && fd[6] <= 23 && fd[7] <= 59)
                printf("%02u/%02u/%02u %02u%02u ", fd[3] % 100U, fd[4], fd[5], fd[6], fd[7]);
            else fputs("--/--/-- ---- ", stdout);
            printf("%-10s %6s %10lu %s\015", attr, "-", size, name);
        } else {
            printf("%s\015", name);
        }
    } else {
        printf("%s\015", name);
    }
    if (_os_close(path)) { fputs("dir: close failed\015", stderr); return 1; }
    return 0;
}

static int native_list_depth(const char *name, const struct native_dir_options *options, int depth)
{
    path_id path; error_code error=_os_open(name,FAM_READ|FAM_DIR|(options->execution?FAM_EXEC:0),&path);
    if(error) {
        path_id file_path;
        if (_os_open(name, FAM_READ | (options->execution ? FAM_EXEC : 0), &file_path) == 0) {
            return native_list_file(name, file_path, options);
        }
        Q9_REPORTF(error, "dir: cannot open %s - ", name); return 1;
    }
    unsigned char dir_fd[256];
    int os9000 = 0;
    if (_os_gs_fd(path, dir_fd) == 0)
        os9000 = dir_fd[0] == 0xfd && dir_fd[1] == 0xb0 && dir_fd[2] == 0xb0 && dir_fd[3] == 0xfd;
    struct native_entry *entries=first_entries, *grown_entries=0;
    unsigned int count=0, capacity=DIR_CAPACITY; int failed=0;
    char **subdirs=0; unsigned int nsub=0, subcap=0;
    int can_descend=options->recursive && depth<(options->max_depth>0 ? options->max_depth : 32);
    for(;;) {
        unsigned char raw[64]; int n=directory_record(path,raw,os9000 ? 64U : 32U);
        if(!n) break;
        if(n<0) { fputs("dir: incomplete directory record\015",stderr); failed=1; break; }
        if(!raw[0]) continue;
        struct native_entry entry; memset(&entry,0,sizeof(entry));
        unsigned int i;
        if (os9000) {
            for(i=0;i<43 && raw[i];i++) {
                if(raw[i]<32 || raw[i]==127 || raw[i]=='/') break;
                entry.name[i]=(char)raw[i];
            }
            if(!entry.name[0] || raw[i]) { fputs("dir: invalid directory name\015",stderr); failed=1; break; }
            entry.id=(u_int32)raw[60] | (u_int32)raw[61]<<8 | (u_int32)raw[62]<<16 | (u_int32)raw[63]<<24;
        } else {
            for(i=0;i<29;i++) {
                unsigned char c=raw[i]&127U;
                if(c<32 || c=='/' || c==127) break;
                entry.name[i]=(char)c;
                if(raw[i]&128U) break;
            }
            if(i==29 || !(raw[i]&128U) || !entry.name[i]) { fputs("dir: invalid directory name\015",stderr); failed=1; break; }
            entry.id=(u_int32)raw[29]<<16 | (u_int32)raw[30]<<8 | raw[31];
        }
        if(!entry.id) { fputs("dir: invalid directory entry ID\015",stderr); failed=1; break; }
        if(!options->all && entry.name[0]=='.') continue;
        if(count==capacity) {
            struct native_entry *larger=(struct native_entry *)malloc(2U*capacity*sizeof(*larger));
            if(!larger) { fprintf(stderr,"dir: not enough memory to list %s\015",name); failed=1; break; }
            memcpy(larger,entries,count*sizeof(*larger));
            free(grown_entries);
            entries=grown_entries=larger; capacity*=2U;
        }
        unsigned int at=count;
        if(options->sorted) while(at && strcmp(entries[at-1].name,entry.name)>0) { entries[at]=entries[at-1]; at--; }
        entries[at]=entry; count++;
    }
    if(!failed) {
        if(!options->plain) {
            printf("\015Directory of %s\015",name);
            if(options->extended) printf("%-7s %-13s %-10s %6s %10s %s\015",
                "Owner","Last modified","Attributes","ID","Size","Name");
        }
        unsigned int width=16, column=0;
        for(unsigned int i=0;i<count;i++) {
            unsigned int n=dir_columns(entries[i].name)+2+(options->mark?1:0);
            if(n>width) width=n;
        }
        unsigned int columns=1;
        if (!options->plain && !options->extended) {
            columns=q9_output_columns()/width;
            if (!columns) columns=1;
        }
        for(unsigned int i=0;i<count;i++) {
            unsigned char fd[256]; int directory=0;
            if(options->extended || options->mark || can_descend) {
                error=_os_gs_fdinf(path,entries[i].id,fd);
                if(error) { Q9_REPORT(error, "dir: metadata read failed - ");failed=1;break; }
                directory=os9000 ? (fd[9]&0x80U)!=0 : (fd[0]&0x80U)!=0;
            }
            if(can_descend && directory && strcmp(entries[i].name,".")!=0 && strcmp(entries[i].name,"..")!=0) {
                size_t nlen=strlen(name), elen=strlen(entries[i].name);
                int need_slash=(nlen>0 && name[nlen-1]!='/');
                char *child=(char *)malloc(nlen+(size_t)need_slash+elen+1);
                if(child) {
                    memcpy(child,name,nlen);
                    if(need_slash) child[nlen]='/';
                    memcpy(child+nlen+(size_t)need_slash,entries[i].name,elen+1);
                    if(nsub==subcap) {
                        unsigned int newcap=subcap ? subcap*2U : 16U;
                        char **grown=(char **)malloc(newcap*sizeof(char *));
                        if(grown) {
                            if(subdirs) { memcpy(grown,subdirs,nsub*sizeof(char *)); free(subdirs); }
                            subdirs=grown; subcap=newcap;
                        }
                    }
                    if(nsub<subcap) subdirs[nsub++]=child;
                    else free(child);
                }
            }
            if(options->extended) {
                char attr[9];
                unsigned char bits=fd[0];
                if(os9000) {
                    unsigned int flags=(unsigned int)fd[8] | (unsigned int)fd[9]<<8;
                    bits=(directory ? 0x80U : 0U) | (flags&4U ? 0x20U : 0U) | (flags&2U ? 0x10U : 0U) | (flags&1U ? 8U : 0U) | (flags&0x400U ? 4U : 0U) | (flags&0x200U ? 2U : 0U) | (flags&0x100U ? 1U : 0U);
                }
                dir_attributes(bits,attr);
                unsigned long size=os9000 ? (unsigned long)fd[20] | (unsigned long)fd[21]<<8 | (unsigned long)fd[22]<<16 | (unsigned long)fd[23]<<24 : (unsigned long)fd[9]<<24 | (unsigned long)fd[10]<<16 | (unsigned long)fd[11]<<8 | fd[12];
                if (os9000) printf("%3u.%-3u ",(unsigned int)fd[14] | (unsigned int)fd[15]<<8,(unsigned int)fd[16] | (unsigned int)fd[17]<<8);
                else printf("%3u.%-3u ",fd[1],fd[2]);
                if(os9000) dir_os9k_date(fd);
                else if(fd[4]>=1 && fd[4]<=12 && fd[5]>=1 && fd[5]<=31 && fd[6]<=23 && fd[7]<=59) printf("%02u/%02u/%02u %02u%02u ",fd[3]%100U,fd[4],fd[5],fd[6],fd[7]);
                else fputs("--/--/-- ---- ",stdout);
                printf("%-10s %6lX %10lu %s%s\015",attr,(unsigned long)entries[i].id,size,entries[i].name,options->mark&&directory?"/":"");
            } else if(options->plain) {
                size_t length=strlen(name);
                printf("%s%s%s%s\015",name,length&&name[length-1]=='/'?"":"/",entries[i].name,options->mark&&directory?"/":"");
            } else {
                unsigned int length=dir_columns(entries[i].name)+(options->mark&&directory?1:0);
                printf("%s%s",entries[i].name,options->mark&&directory?"/":"");
                if(++column==columns) { putchar('\015');column=0; }
                else for(unsigned int pad=length;pad<width;pad++) putchar(' ');
            }
        }
        if(!options->plain && !options->extended && column) putchar('\015');
    }
    free(grown_entries);
    if(_os_close(path)) { fputs("dir: close failed\015",stderr);failed=1; }
    /* A directory that cannot be listed does not hide the ones after it. */
    for(unsigned int i=0;i<nsub;i++) {
        failed|=native_list_depth(subdirs[i],options,depth+1);
        free(subdirs[i]);
    }
    free(subdirs);
    return failed;
}
static int native_list(const char *name, const struct native_dir_options *options)
{
    return native_list_depth(name, options, 0);
}
int main(int argc,char **argv)
{
    struct native_dir_options options={.sorted=1}; int operands=0,status=0;
    for(int i=1;i<argc;i++) {
        if(argv[i][0]!='-') { operands++;continue; }
        if(!argv[i][1]) { dir_usage();return 1; }
        for(const char *p=argv[i]+1;*p;p++) {
            if(*p=='?') { dir_usage();return 0; }
            if(*p=='a') options.all=1;
            else if(*p=='u') options.plain=1;
            else if(*p=='s') options.sorted=0;
            else if(*p=='e') options.extended=1;
            else if(*p=='d') options.mark=1;
            else if(*p=='x') options.execution=1;
            else if(*p=='r') {
                options.recursive=1;
                if(p[1]=='=') {
                    int depth=0;
                    p+=2;
                    if(*p<'0' || *p>'9') { fputs("dir: invalid -r depth\015",stderr); return 1; }
                    while(*p>='0' && *p<='9') { depth=depth*10+(*p-'0'); p++; }
                    options.max_depth=depth;
                    p--;
                }
            }
            else { fprintf(stderr,"dir: unsupported option '%c'\015",*p);return 1; }
        }
    }
    if(!operands) {
#if Q9_TOOL_PARAMBLOCK
        return native_list(".",&options);
#else
        struct q9_directory_paths paths;
        error_code error=q9_get_directories(&paths);
        if(error) { Q9_REPORT(error, "dir: directory query failed - ");return 1; }
        return native_list(options.execution?paths.execution:paths.data,&options);
#endif
    }
    for(int i=1;i<argc;i++) if(argv[i][0]!='-') status|=native_list(argv[i],&options);
    return status;
}
