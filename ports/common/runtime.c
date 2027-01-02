/* Shared runtime implementation, included by each target translation unit.
 * The port supplies service/service3/service4 and runtime_state(). */
int makdir(const char *name, int mode, int permissions, int size)
{ return service4(Q9A_I_MAKDIR,(uintptr_t)name,(uint32_t)mode,(uint32_t)permissions,(uint32_t)size).value<0?-1:0; }
/* Fill a stat record from a 256-byte file descriptor of classic or OS-9000 RBF. */
#define FD_OS9K_FLAGS  8U      /* OS-9000: u16 LE permission and type word */
#define FD_OS9K_GROUP  14U
#define FD_OS9K_OWNER  16U
#define FD_OS9K_LINKS  18U
#define FD_OS9K_SIZE   20U
#define FD_OS9K_MTIME  32U     /* u32 LE seconds since 1970 */
#define FD_OS9K_DIR    0x8000U
#define FD_CLASSIC_DIR 0x80U   /* classic attributes: d s PE PW PR E W R */
static u_int32 fd_le(const unsigned char *p, unsigned bytes)
{ u_int32 v=0; while (bytes--) v=v<<8|p[bytes]; return v; }
static void fd_to_stat(const unsigned char *fd, struct stat *out)
{
    if (fd[0]==0xfd && fd[1]==0xb0 && fd[2]==0xb0 && fd[3]==0xfd) {
        u_int32 flags=fd_le(fd+FD_OS9K_FLAGS,2);
        out->st_mode=(flags&FD_OS9K_DIR ? S_IFDIR : 0) |
            (flags&0x100U ? S_IREAD : 0) | (flags&0x200U ? S_IWRITE : 0) | (flags&0x400U ? S_IEXEC : 0) |
            (flags&0x10U ? S_IGREAD : 0) | (flags&0x20U ? S_IGWRITE : 0) | (flags&0x40U ? S_IGEXEC : 0) |
            (flags&1U ? S_IOREAD : 0) | (flags&2U ? S_IOWRITE : 0) | (flags&4U ? S_IOEXEC : 0);
        out->st_gid=(u_int16)fd_le(fd+FD_OS9K_GROUP,2);
        out->st_uid=(u_int16)fd_le(fd+FD_OS9K_OWNER,2);
        out->st_nlink=(u_int16)fd_le(fd+FD_OS9K_LINKS,2);
        out->st_size=fd_le(fd+FD_OS9K_SIZE,4);
        out->st_mtime=(time_t)fd_le(fd+FD_OS9K_MTIME,4);
        return;
    }
    unsigned att=fd[0];
    out->st_mode=(att&FD_CLASSIC_DIR ? S_IFDIR : 0) | (att&0x40U ? S_ISHARE : 0) |
        (att&1U ? S_IREAD|S_IGREAD : 0) | (att&2U ? S_IWRITE|S_IGWRITE : 0) | (att&4U ? S_IEXEC|S_IGEXEC : 0) |
        (att&8U ? S_IOREAD : 0) | (att&0x10U ? S_IOWRITE : 0) | (att&0x20U ? S_IOEXEC : 0);
    out->st_gid=fd[1]; out->st_uid=fd[2];
    if (fd[4]>=1 && fd[4]<=12 && fd[5]>=1 && fd[5]<=31 && fd[6]<=23 && fd[7]<=59) {
        struct tm when={0,fd[7],fd[6],fd[5],fd[4]-1,fd[3],0,0,0};
        out->st_mtime=mktime(&when);
    }
    out->st_nlink=fd[8];
    out->st_size=(u_int32)fd[9]<<24 | (u_int32)fd[10]<<16 | (u_int32)fd[11]<<8 | fd[12];
}
int q9_stat_mode(const char *name, u_int32 mode, struct stat *out)
{
    u_int32 open_mode = mode ? mode : FAM_READ;
    memset(out,0,sizeof(*out));
    struct result opened=service(Q9A_I_OPEN,(uintptr_t)name,open_mode|Q9A_MODE_DIR);
    if (opened.value>=0) out->st_mode=S_IFDIR;
    else opened=service(Q9A_I_OPEN,(uintptr_t)name,open_mode);
    if (opened.value<0) return -1;
    /* The descriptor gives type, permissions, owner and time; it decides, because some managers
     * also open a plain file in directory mode. A manager without it (a device, FAT through DHF)
     * leaves the directory bit of the open and the size only. */
    unsigned char *fd=malloc(256);
    if (fd && service4(Q9A_I_GETSTT,(uint64_t)opened.value,Q9A_SS_FD,(uintptr_t)fd,256).value>=0) {
        fd_to_stat(fd,out);
    } else {
        int64_t size=service(Q9A_I_GETSTT,(uint64_t)opened.value,Q9A_SS_SIZE).value;
        if (size>=0) out->st_size=(u_int32)size;
    }
    free(fd);
    return service(Q9A_I_CLOSE,(uint64_t)opened.value,0).value<0?-1:0;
}
int stat(const char *name, struct stat *out) { return q9_stat_mode(name,0,out); }
char *strcpy(char *out, const char *in)
{ char *start=out; do { *out=*in; out++; } while (*in++); return start; }
char *strtok(char *text, const char *separators)
{
    char *p = text ? text : runtime_state()->strtok_next, *start;
    if (!p) return NULL;
    while (*p && strchr(separators, *p)) p++;
    if (!*p) { runtime_state()->strtok_next = NULL; return NULL; }
    start = p;
    while (*p && !strchr(separators, *p)) p++;
    if (*p) *p++ = 0;
    runtime_state()->strtok_next = p;
    return start;
}
char *strchr(const char *in, int value)
{ do { if (*in==(char)value) return (char *)in; } while (*in++); return 0; }
error_code q9_link_resident(const char *name)
{
    int64_t result=service(Q9A_LINK,(uintptr_t)name,Q9A_LINK_KEEP).value;
    return result<0?(error_code)-result:0;
}
error_code q9_unload_resident(const char *name)
{
    int64_t result=service(Q9A_UNLOAD,(uintptr_t)name,0).value;
    return result<0?(error_code)-result:0;
}
error_code q9_load_resident(const char *name, u_int32 mode)
{
    int64_t result=service(Q9A_LOAD,(uintptr_t)name,mode|Q9A_LOAD_KEEP).value;
    return result<0?(error_code)-result:0;
}
error_code _os_gs_popt(u_int32 path, scf_path_opts *options)
{
    int64_t n = service4(Q9A_I_GETSTT, path, Q9A_SS_PATHOPT, (uintptr_t)options, sizeof(*options)).value;
    return n < 0 ? (error_code)-n : 0;
}
unsigned q9_output_columns(void)
{
    int64_t size = service(Q9A_I_GETSTT, 1, Q9A_SS_WSIZE).value;
    unsigned columns = (uint32_t)size & 0xffffU;
    if (size > 0 && columns) return columns;

    const char *setting = getenv("COLUMNS");
    if (setting && *setting >= '1' && *setting <= '9') {
        char *end;
        unsigned long width = strtoul(setting, &end, 10);
        if (!*end && width > 0 && width <= 0xffffU) return (unsigned)width;
    }
    return 80;
}
error_code _os_ss_popt(u_int32 path, const scf_path_opts *options)
{
    int64_t n = service4(Q9A_I_SETSTT, path, Q9A_SS_PATHOPT, (uintptr_t)options, sizeof(*options)).value;
    return n < 0 ? (error_code)-n : 0;
}
/* SS_Attr: the file manager decides; the Q9 RBF managers do not implement it yet (unknown service). */
error_code _os_ss_attr(path_id path, u_int32 attributes)
{
    int64_t n = service4(Q9A_I_SETSTT, path, Q9A_SS_ATTR, attributes, 0).value;
    return n < 0 ? (error_code)-n : 0;
}
/* system(): the native runtime cannot start a shell yet (no fork in the tool runtime). */
int system(const char *command)
{
    (void)command;
    return -1;
}
error_code _os_alias(const char *name,const char *target)
{
    int64_t rc=service(Q9A_ALIAS,(uintptr_t)name,(uintptr_t)target).value;
    return rc<0?(error_code)-rc:0;
}
error_code _os_rdalst(char *out,u_int32 *count)
{
    int64_t rc=service(Q9A_RDALST,(uintptr_t)out,*count).value;
    if(rc<0) return (error_code)-rc;
    *count=(u_int32)rc;
    return 0;
}
int q9_report_error(u_int32 path,u_int32 error)
{
    int64_t rc = service4(Q9A_I_SETSTT,path,Q9A_SS_PERR,(uintptr_t)&error,sizeof(error)).value;
    return rc < 0 ? (error_code)-rc : 0;
}
static error_code volume_space(u_int32 path, unsigned code, struct q9_volume_space *space)
{
    int64_t rc = service4(Q9A_I_GETSTT, path, code, (uintptr_t)space, sizeof(*space)).value;
    return rc < 0 ? (error_code)-rc : 0;
}
error_code q9_gs_space_step(u_int32 path, struct q9_volume_space *space)
{ return volume_space(path, Q9A_SS_SPACE_STEP, space); }
error_code q9_gs_space_cached(u_int32 path, struct q9_volume_space *space)
{ return volume_space(path, Q9A_SS_SPACE_CACHED, space); }
error_code q9_gs_space(u_int32 path, struct q9_volume_space *space)
{ return volume_space(path, Q9A_SS_SPACE, space); }
error_code _os_gs_size(u_int32 path, u_int32 *size)
{
    if (!size) return 225;
    int64_t n = service(Q9A_I_GETSTT, path, Q9A_SS_SIZE).value;
    if (n < 0) return (error_code)-n;
    *size = (u_int32)n;
    return 0;
}
/* Size of a device in sectors (OS-9 SS_DSize); a raw path "<device>@" of a block volume. */
error_code _os_gs_dsize(u_int32 path, u_int32 *sectors)
{
    if (!sectors) return 225;
    int64_t n = service(Q9A_I_GETSTT, path, 0x26).value;
    if (n < 0) return (error_code)-n;
    *sectors = (u_int32)n;
    return 0;
}
error_code q9_get_directories(struct q9_directory_paths *paths)
{
    _Static_assert(sizeof(*paths)==sizeof(struct q9a_directories),"directory snapshot ABI");
    int64_t n=service(Q9A_DIRECTORIES,(uintptr_t)paths,0).value;
    return n<0?(error_code)-n:0;
}
error_code _os_chgdir(const char *name,u_int32 mode)
{
    int64_t n=service(Q9A_I_CHDIR,(uintptr_t)name,mode).value;
    return n<0?(error_code)-n:0;
}
error_code _os_delete(const char *name, u_int32 mode)
{
    int64_t result=service(Q9A_I_DELETE,(uintptr_t)name,mode).value;
    return result<0?(error_code)-result:0;
}
error_code _os_gs_fd(u_int32 path, unsigned char *fd)
{
    int64_t result=service4(Q9A_I_GETSTT,path,Q9A_SS_FD,(uintptr_t)fd,256).value;
    return result<0?(error_code)-result:0;
}
int unlinkx(const char *name, int mode)
{
    return service(Q9A_I_DELETE, (uintptr_t)name, (uint64_t)(unsigned int)mode).value < 0 ? -1 : 0;
}
error_code _os_seek(path_id path,u_int32 offset)
{
    int64_t n=service(Q9A_I_SEEK,path,offset).value;
    return n<0?(error_code)-n:0;
}
error_code _os_open(const char *name, u_int32 mode, path_id *path)
{
    if (!path) return 225;
    int64_t n = service(Q9A_I_OPEN, (uintptr_t)name, mode).value;
    if (n < 0) return (error_code)-n;
    *path = (path_id)n; return 0;
}
error_code _os_read(path_id path, void *buffer, u_int32 *count)
{
    if (!count) return 225;
    int64_t n = service3(Q9A_I_READ, path, (uintptr_t)buffer, *count).value;
    if (n < 0) { *count = 0; return (error_code)-n; }
    *count = (u_int32)n; return 0;
}
error_code _os_close(path_id path)
{
    int64_t n = service(Q9A_I_CLOSE, path, 0).value;
    return n < 0 ? (error_code)-n : 0;
}
error_code _os_gs_ready(path_id path, u_int32 *count)
{
    int64_t n = service(Q9A_I_GETSTT, path, Q9A_SS_READY).value;
    if (n < 0) { if (count) *count = 0; return (error_code)-n; }
    if (count) *count = (u_int32)n;
    return 0;
}
error_code _os_gs_fdinf(u_int32 path, u_int32 id, unsigned char *fd)
{
    if (!fd) return 225;
    struct q9a_fd_info info = {.id = id};
    int64_t n = service4(Q9A_I_GETSTT, path, Q9A_SS_FDINFO, (uintptr_t)&info, sizeof(info)).value;
    if (n < 0) return (error_code)-n;
    memcpy(fd, info.fd, sizeof(info.fd)); return 0;
}
#define file_error (runtime_state()->errors)
#define file_eof (runtime_state()->eof)
static int descriptor(FILE *file) { uintptr_t f = (uintptr_t)file; return f >= 1 && f <= 32 ? (int)f - 1 : -1; }
/* Output as the OS-9 C library writes it: to an SCF path (a terminal) line by line with
 * I$WritLn, so SCF adds the line feed after CR as PD.ALF says; to files and pipes unchanged, so
 * an OS-9 text file holds CR only. The kind of each path is looked up once; the marker values
 * make a not yet initialised cell count as unknown. */
#define OUT_RAW   0x5AU
#define OUT_LINES 0xA5U
static int out_lines(int fd)
{
    unsigned char *kind = &runtime_state()->out_kind[fd];
    if (*kind != OUT_RAW && *kind != OUT_LINES) {
        /* The full option record is large (560 bytes): not on the stack of a printf. */
        scf_path_opts *options = malloc(sizeof(*options));
        *kind = options && _os_gs_popt((u_int32)fd, options) == 0 ? OUT_LINES : OUT_RAW;
        free(options);
    }
    return *kind == OUT_LINES;
}
int isatty(int fd)
{
    if (fd < 0 || fd >= 32) return 0;
    return out_lines(fd);
}
/* One write of at most size bytes: raw, or on a terminal one line up to and including its CR.
 * Returns the number of bytes of data taken, or the negative error number. */
static int64_t put_out(int fd, const unsigned char *data, size_t size)
{
    size_t n = 0;
    if (!out_lines(fd)) return service3(Q9A_I_WRITE, (uint64_t)fd, (uintptr_t)data, size).value;
    while (n < size && data[n] != '\r') n++;
    if (n < size) n++;
#ifdef Q9A_MAX_IO
    if (n > Q9A_MAX_IO) n = Q9A_MAX_IO;
#endif
    return service3(Q9A_I_WRITLN, (uint64_t)fd, (uintptr_t)data, n).value;
}
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b)
{ while (*a && *a == *b) { a++; b++; } return (unsigned char)*a - (unsigned char)*b; }
int strncmp(const char *a, const char *b, size_t n)
{ while (n && *a && *a == *b) { a++; b++; n--; } return n ? (unsigned char)*a - (unsigned char)*b : 0; }
void *memcpy(void *d, const void *s, size_t n)
{ unsigned char *p=d; const unsigned char *q=s; while (n--) *p++=*q++; return d; }
void *memset(void *d, int c, size_t n)
{ unsigned char *p=d; while (n--) *p++=(unsigned char)c; return d; }

struct output { char data[128]; size_t used; int count, error; FILE *file; char *destination; size_t capacity, length; int memory; };
static void flush(struct output *out)
{
    size_t sent=0;
    while(sent<out->used) {
        int64_t n=put_out(descriptor(out->file),(const unsigned char *)out->data+sent,out->used-sent);
        if(n<=0 || (uint64_t)n>out->used-sent){out->error=1;break;}
        sent+=(size_t)n;
    }
    out->used = 0;
}
static void byte(struct output *out, char c)
{
    if (out->memory) { if(out->length+1<out->capacity)out->destination[out->length]=c;out->length++;return; }
    if (out->used == sizeof(out->data)) flush(out);
    out->data[out->used++] = c;
}
static void emit(struct output *out, char c)
{
    byte(out, c); out->count++;          /* the terminal adds the line feed (PD.ALF) */
}
static int format_output(FILE *file, char *destination, size_t capacity, const char *format, va_list args)
{
    if (file && descriptor(file) < 0) return EOF;
    struct output out = {.used=0, .count=0, .error=0, .file=file, .destination=destination, .capacity=capacity, .memory=!file};
    while (*format) {
        if (*format != '%') { emit(&out, *format++); continue; }
        format++;
        if (*format == '%') { emit(&out, *format++); continue; }
        int zero = 0, left = 0, width = 0, wide = 0;
        while (*format == '-' || *format == '0') {
            if (*format == '-') left = 1; else zero = 1;
            format++;
        }
        if (left) zero = 0;
        if (*format == '*') {                       /* width from the arguments; negative: left */
            width = va_arg(args, int); format++;
            if (width < 0) { left = 1; zero = 0; width = -width; }
            if (width > 100) width = 100;
        }
        while (*format >= '0' && *format <= '9') { if (width < 100) width = width*10 + *format-'0'; format++; }
        int precision=-1;
        if(*format=='.'){format++;precision=0;if(*format=='*'){precision=va_arg(args,int);format++;}else while(*format>='0'&&*format<='9')precision=precision*10+*format++-'0';}
        if(*format=='z'){wide=1;format++;}
        if (*format == 'l') { wide = 1; format++; if (*format == 'l') { wide = 2; format++; } }
        char kind = *format ? *format++ : 0;
        if (kind == 's') {
            const char *s = va_arg(args, const char *); if (!s) s = "(null)";
            int length = (int)strlen(s);
            if(precision>=0 && length>precision)length=precision;
            if (!left) while (width-- > length) emit(&out, ' ');
            for(int i=0;i<length;i++)emit(&out,s[i]);
            if (left) while (width-- > length) emit(&out, ' ');
        } else if (kind == 'c') emit(&out, (char)va_arg(args, int));
        else if (kind == 'd' || kind == 'i' || kind == 'u' || kind == 'x' || kind == 'X' || kind == 'p') {
            uint64_t value; int negative = 0;
            if (kind == 'd' || kind == 'i') {
                int64_t signed_value = wide == 2 ? va_arg(args, long long) : wide ? va_arg(args, long) : va_arg(args, int);
                negative = signed_value < 0; value = (uint64_t)signed_value;
                if (negative) value = 0 - value;
            } else if (kind == 'p') value = (uintptr_t)va_arg(args, void *);
            else value = wide == 2 ? va_arg(args, unsigned long long) : wide ? va_arg(args, unsigned long) : va_arg(args, unsigned int);
            unsigned int base = (kind == 'x' || kind == 'X' || kind == 'p') ? 16 : 10;
            const char *digits = kind == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
            char buffer[32]; unsigned int length = 0;
            do { buffer[length++] = digits[value % base]; value /= base; } while (value);
            int total = (int)length + negative;
            if (zero && negative) emit(&out, '-');
            if (!left) while (width-- > total) emit(&out, zero ? '0' : ' ');
            if (!zero && negative) emit(&out, '-');
            while (length) emit(&out, buffer[--length]);
            if (left) while (width-- > total) emit(&out, ' ');
        } else { emit(&out, '%'); if (kind) emit(&out, kind); }
    }
    flush(&out); if(out.memory && out.capacity)out.destination[out.length<out.capacity?out.length:out.capacity-1]=0;
    return out.error ? EOF : out.count;
}
int vfprintf(FILE *file, const char *format, va_list args)
{ return format_output(file,NULL,0,format,args); }
int fprintf(FILE *f, const char *s, ...)
{ va_list ap; va_start(ap,s); int n=vfprintf(f,s,ap); va_end(ap); return n; }
int printf(const char *s, ...)
{ va_list ap; va_start(ap,s); int n=vfprintf(stdout,s,ap); va_end(ap); return n; }
int fputs(const char *s, FILE *f)
{ return fprintf(f,"%s",s); }
/* Byte streams such as tr must preserve CR, even on redirected stdout. */
int fputc(int c, FILE *f)
{
    unsigned char byte = (unsigned char)c;
    return fwrite(&byte, 1, 1, f) == 1 ? byte : EOF;
}
int putchar(int c) { return fprintf(stdout,"%c",c) < 0 ? EOF : (unsigned char)c; }
FILE *fopen(const char *path, const char *mode)
{
    if(!mode || (mode[0]!='r' && mode[0]!='w' && mode[0]!='a'))return NULL;
    int update=0, binary=0;
    for(size_t i=1;mode[i];i++) {
        if(mode[i]=='+' && !update)update=1;
        else if(mode[i]=='b' && !binary)binary=1;
        else return NULL;
    }
    unsigned access=update?3:mode[0]=='r'?1:2;
    int64_t fd;
    if(mode[0]=='r')fd=service(Q9A_I_OPEN,(uintptr_t)path,access).value;
    else {
        fd=service4(Q9A_I_CREATE,(uintptr_t)path,access,Q9A_PERM_DEFAULT,0).value;
        if(fd==-218) {
            fd=service(Q9A_I_OPEN,(uintptr_t)path,access).value;
            if(fd>=0 && mode[0]=='w' && service4(Q9A_I_SETSTT,fd,Q9A_SS_SIZE,0,0).value<0) {
                service(Q9A_I_CLOSE,fd,0); return NULL;
            }
        }
        if(fd>=0 && mode[0]=='a') {
            int64_t size=service(Q9A_I_GETSTT,fd,Q9A_SS_SIZE).value;
            if(size<0 || service(Q9A_I_SEEK,fd,size).value<0) {
                service(Q9A_I_CLOSE,fd,0); return NULL;
            }
        }
    }
    if(fd<0)return NULL;
    if(fd>=32){service(Q9A_I_CLOSE,fd,0);return NULL;}
    file_error[fd]=file_eof[fd]=runtime_state()->skip_lf[fd]=runtime_state()->out_kind[fd]=0;
    runtime_state()->unget[fd]=0;
    return (FILE *)(uintptr_t)(fd+1);
}
int fclose(FILE *file)
{
    int fd = descriptor(file);
    return fd < 0 || service(Q9A_I_CLOSE, (uint64_t)fd, 0).value < 0 ? EOF : 0;
}
size_t fread(void *buffer, size_t size, size_t count, FILE *file)
{
    int fd = descriptor(file);
    if (fd < 0 || !size || !count) return 0;
    if (count > SIZE_MAX / size) { file_error[fd] = 1; return 0; }
    size_t wanted = size * count, done = 0;
    if (runtime_state()->unget[fd]) {                  /* a character given back by ungetc */
        ((unsigned char *)buffer)[done++] = (unsigned char)(runtime_state()->unget[fd] - 1U);
        runtime_state()->unget[fd] = 0;
    }
    while (done < wanted) {
        size_t chunk = wanted - done > 4096 ? 4096 : wanted - done;
        int64_t n = service3(Q9A_I_READ, (uint64_t)fd, (uintptr_t)((unsigned char *)buffer + done), chunk).value;
        if (n < 0) { if (n == -211) file_eof[fd] = 1; else file_error[fd] = 1; break; }
        if (!n) { file_eof[fd] = 1; break; }
        done += (size_t)n;
    }
    return done / size;
}
int fgetc(FILE *file) { unsigned char c; return fread(&c, 1, 1, file) == 1 ? c : EOF; }
int ungetc(int c, FILE *file)
{
    int fd = descriptor(file);
    if (fd < 0 || c == EOF || runtime_state()->unget[fd]) return EOF;
    runtime_state()->unget[fd] = (unsigned short)((unsigned char)c + 1U);
    file_eof[fd] = 0;
    return (unsigned char)c;
}
#define HEAP_GROW_MIN 1024U
/* The ports have no process environment yet (see SYSTEM/printenv). */
void q9_runtime_set_params(const char *parameters, uint32_t param_size)
{
    struct q9_runtime_state *st = runtime_state();
    st->params = parameters;
    st->param_size = param_size;
    st->env_buf = NULL;
    st->heap = NULL;
    st->heap_grow = HEAP_GROW_MIN;
}

char *getenv(const char *name)
{
    struct q9_runtime_state *st = runtime_state();
    const unsigned char *p = (const unsigned char *)st->params;
    uint32_t size = st->param_size;
    uint32_t marker = size, arglen = 0U, envstart, i;
    size_t nlen;

    if (!p || !name || !*name || size < 8U) return NULL;
    nlen = strlen(name);
    for (i = 0U; i + 6U <= size; ++i) {
        if (p[i] == 0xFCU && p[i + 1U] == 0U) {
            uint32_t off = ((uint32_t)p[i + 2U] << 24) | ((uint32_t)p[i + 3U] << 16) |
                           ((uint32_t)p[i + 4U] << 8) | (uint32_t)p[i + 5U];
            if (off == i + 6U && off < size) { marker = i; break; }
        }
    }
    if (marker == size) return NULL;
    while (arglen < marker && p[arglen] != 0U && p[arglen] != '\r') ++arglen;
    envstart = arglen;
    if (envstart < marker && p[envstart] == 0U) ++envstart;
    if (envstart < marker && p[envstart] == '\r') ++envstart;
    while (envstart < marker && p[envstart] == 0U) ++envstart;
    i = envstart;
    while (i < marker) {
        uint32_t start, len;
        while (i < marker && (p[i] == ' ' || p[i] == 0U || p[i] == '\r')) ++i;
        if (i >= marker) break;
        start = i;
        while (i < marker && p[i] != ' ' && p[i] != 0U && p[i] != '\r') ++i;
        len = i - start;
        if (len > nlen && p[start + nlen] == '=' &&
            memcmp(p + start, name, nlen) == 0) {
            uint32_t vlen = len - (uint32_t)nlen - 1U;
            if (vlen >= 96U) vlen = 95U;
            if (!st->env_buf) st->env_buf = (char *)malloc(96U);
            if (!st->env_buf) return NULL;
            memcpy(st->env_buf, p + start + nlen + 1U, vlen);
            st->env_buf[vlen] = 0;
            return st->env_buf;
        }
    }
    return NULL;
}

/* Directory reading: records of classic RBF (32 bytes, name ends with bit 7, 24-bit FD address)
 * or OS-9000 RBF (64 bytes, NUL-terminated name, 32-bit LE FD address at 60). */
#define DIR_RECORD_CLASSIC 32U
#define DIR_RECORD_OS9K    64U
#define DIR_NAME_CLASSIC   29U
#define DIR_NAME_OS9K      43U
#define DIR_ID_OS9K        60U
struct q9_dir { int64_t path; unsigned record; struct direct entry; };
DIR *opendir(const char *name)
{
    int64_t path = service(Q9A_I_OPEN, (uintptr_t)name, FAM_READ | Q9A_MODE_DIR).value;
    if (path < 0) return NULL;
    DIR *dir = malloc(sizeof(*dir));
    unsigned char *fd = malloc(256);
    if (!dir || !fd) { free(dir); free(fd); service(Q9A_I_CLOSE, (uint64_t)path, 0); return NULL; }
    dir->path = path; dir->record = DIR_RECORD_CLASSIC;
    if (service4(Q9A_I_GETSTT, (uint64_t)path, Q9A_SS_FD, (uintptr_t)fd, 256).value >= 0 &&
        fd[0] == 0xfd && fd[1] == 0xb0 && fd[2] == 0xb0 && fd[3] == 0xfd)
        dir->record = DIR_RECORD_OS9K;
    free(fd);
    return dir;
}
struct direct *readdir(DIR *dir)
{
    unsigned char raw[DIR_RECORD_OS9K];
    if (!dir) return NULL;
    for (;;) {
        unsigned got = 0, i;
        while (got < dir->record) {
            int64_t n = service3(Q9A_I_READ, (uint64_t)dir->path, (uintptr_t)(raw + got), dir->record - got).value;
            if (n <= 0) return NULL;
            got += (unsigned)n;
        }
        if (!raw[0]) continue;                          /* free slot */
        memset(&dir->entry, 0, sizeof(dir->entry));
        if (dir->record == DIR_RECORD_OS9K) {
            for (i = 0; i < DIR_NAME_OS9K && raw[i]; i++) dir->entry.d_name[i] = (char)raw[i];
            dir->entry.d_addr = fd_le(raw + DIR_ID_OS9K, 4);
        } else {
            for (i = 0; i < DIR_NAME_CLASSIC; i++) {
                dir->entry.d_name[i] = (char)(raw[i] & 0x7fU);
                if (raw[i] & 0x80U) break;
            }
            dir->entry.d_addr = (u_int32)raw[29] << 16 | (u_int32)raw[30] << 8 | raw[31];
        }
        if (dir->entry.d_name[0]) return &dir->entry;
    }
}
int closedir(DIR *dir)
{
    if (!dir) return -1;
    int result = service(Q9A_I_CLOSE, (uint64_t)dir->path, 0).value < 0 ? -1 : 0;
    free(dir);
    return result;
}
int ferror(FILE *file) { int fd = descriptor(file); return fd < 0 ? 1 : file_error[fd]; }
int feof(FILE *file) { int fd = descriptor(file); return fd < 0 ? 0 : file_eof[fd]; }
long ftell(FILE *file)
{
    int fd = descriptor(file);
    return fd < 0 ? -1 : (long)service(Q9A_I_GETSTT, (uint64_t)fd, 5).value;
}
int fseek(FILE *file, long offset, int whence)
{
    int fd = descriptor(file);
    if (fd < 0 || (whence != SEEK_SET && whence != SEEK_CUR && whence != SEEK_END)) return -1;
    int64_t base = whence == SEEK_SET ? 0 : service(Q9A_I_GETSTT, (uint64_t)fd, whence == SEEK_CUR ? 5 : 2).value;
    if (base < 0 || offset < -base || offset > (int64_t)UINT32_MAX - base ||
        service(Q9A_I_SEEK, (uint64_t)fd, (uint64_t)(base + offset)).value < 0) { file_error[fd] = 1; return -1; }
    file_eof[fd] = 0;
    runtime_state()->skip_lf[fd]=0;
    return 0;
}
char *fgets(char *s, int n, FILE *file)
{
    if (n < 2) return NULL;
    int i = 0;
    while (i < n - 1) {
        int c = fgetc(file);
        int fd=descriptor(file);
        if (fd>=0 && runtime_state()->skip_lf[fd]) {
            runtime_state()->skip_lf[fd]=0;
            if(c=='\n') continue;
        }
        if(fd>=0 && c=='\r') runtime_state()->skip_lf[fd]=1;
        if (c == EOF || (file == stdin && c == 4)) break;
        s[i++] = (char)c; if (c == '\r' || c == '\n') break;
    }
    s[i] = 0; return i ? s : NULL;
}
unsigned long strtoul(const char *s, char **end, int base)
{
    const char *start=s; unsigned long value=0; int negative=0, digits=0;
    while (*s==' ' || *s=='\t') s++;
    if (*s=='-' || *s=='+') negative=*s++=='-';
    if ((base==0 || base==16) && s[0]=='0' && (s[1]=='x' || s[1]=='X')) { base=16; s+=2; }
    if (!base) base=*s=='0' ? 8 : 10;
    while (*s) {
        int d=*s>='0'&&*s<='9'?*s-'0':*s>='a'&&*s<='f'?*s-'a'+10:*s>='A'&&*s<='F'?*s-'A'+10:99;
        if (d>=base) break;
        if (value > (~0UL-(unsigned int)d)/(unsigned int)base) value=~0UL;
        else value=value*(unsigned int)base+(unsigned int)d;
        digits++; s++;
    }
    if (end) *end=(char *)(digits?s:start);
    return negative?0-value:value;
}
int atoi(const char *s) { return (int)strtoul(s,NULL,10); }
time_t time(time_t *out)
{
    struct q9a_time value;
    time_t result=service(Q9A_TIME,(uintptr_t)&value,0).value<0 ? -1 : (time_t)value.seconds;
    if (out) *out=result;
    return result;
}
/* Gregorian inverse adapted from Q9-OS q9m68k_date.c; epoch-based native UTC. */
struct tm *gmtime(const time_t *t)
{
#define result (runtime_state()->calendar)
    static const unsigned int preceding[]={0,31,59,90,120,151,181,212,243,273,304,334};
    if (!t || *t<0 || (uint64_t)*t>UINT32_MAX) return NULL;
    uint32_t days=(uint32_t)((uint64_t)*t/86400), seconds=(uint32_t)((uint64_t)*t%86400);
    uint32_t l=days+2440588+68569, n=4*l/146097;
    l=l-(146097*n+3)/4;
    uint32_t i=4000*(l+1)/1461001;
    l=l-1461*i/4+31;
    uint32_t j=80*l/2447, day=l-2447*j/80;
    l=j/11;
    uint32_t month=j+2-12*l, year=100*(n-49)+i+l;
    result=(struct tm){.tm_sec=(int)(seconds%60),.tm_min=(int)(seconds/60%60),
        .tm_hour=(int)(seconds/3600),.tm_mday=(int)day,.tm_mon=(int)month-1,
        .tm_year=(int)year-1900,.tm_wday=(int)((days+4)%7),
        .tm_yday=(int)(preceding[month-1]+day-1+(month>2 && !(year%4) && (year%100 || !(year%400)))),.tm_isdst=0};
    return &result;
#undef result
}
struct tm *localtime(const time_t *t) { return gmtime(t); } /* UTC until timezone configuration is supported. */

#include "../../include/q9_memory_map.h"
error_code q9_gblkmp(void *buffer, struct q9_gblkmp_info *info)
{
    struct q9a_memory memory;
    if (service(Q9A_MEMORY,(uintptr_t)&memory,0).value) return 1;
#ifndef __Q9_NATIVE64__
    if (memory.total>UINT32_MAX || memory.free>UINT32_MAX) return 1;
#endif
    info->minimum_block=16; info->fragments=0; info->total_ram=(q9_map_word)memory.total; info->total_free=(q9_map_word)memory.free;
    for (unsigned int i=0;;i++) {
        struct q9a_segment segment;
        if (service(Q9A_MEMMAP,i,(uintptr_t)&segment).value) break;
#ifndef __Q9_NATIVE64__
        if (segment.address>UINT32_MAX || segment.size>UINT32_MAX) return 1;
#endif
        if (i<128) { ((q9_map_word *)buffer)[i*2]=(q9_map_word)segment.address; ((q9_map_word *)buffer)[i*2+1]=(q9_map_word)segment.size; }
        info->fragments++;
    }
    return 0;
}
error_code q9_module_entry(u_int32 index, struct mod_dir *out)
{
    struct q9a_module m;
    if(!out) return 225;
    if(service(Q9A_MODULE,index,(uintptr_t)&m).value) return 221;
    memset(out,0,sizeof(*out));
    out->md_mptr=(void *)(uintptr_t)m.address; out->md_static=m.data_size; out->md_size=m.size;
    out->md_link=(int32_t)m.links; out->md_type=(u_int16)m.type; out->md_language=m.language;
    out->md_owner=m.owner; out->md_access=m.access; out->md_attrrev=m.attrrev; out->md_edition=m.edition;
    memcpy(out->md_name,m.name,sizeof(out->md_name)); return 0;
}
error_code _os_get_moddir(struct mod_dir *out, u_int32 *size)
{
    unsigned int count=0, capacity=*size/sizeof(*out);
    struct mod_dir entry;
    while(!q9_module_entry(count,&entry)) {
        if(count==capacity) return 1;
        out[count++]=entry;
    }
    *size=count*sizeof(*out); return 0;
}
error_code _os_get_prtbl(void *buffer, u_int32 *size)
{
    if (*size<4) return 1;
    unsigned int count=0, capacity=(*size-4)/4; u_int32 *ids=buffer;
    for (;;) {
        struct q9a_process p;
        if (service(Q9A_PROCESS,count,(uintptr_t)&p).value) break;
        if (count==capacity) return 1;
        ids[++count]=p.pid;
    }
    ids[0]=count; *size=(count+1)*4; return 0;
}
error_code _os_gprdsc(process_id id, struct q9_process_snapshot *out, u_int32 *size)
{
    if (*size<sizeof(*out)) return 1;
    for (unsigned int i=0;;i++) {
        struct q9a_process p;
        if (service(Q9A_PROCESS,i,(uintptr_t)&p).value) return 1;
        if (p.pid!=id) continue;
        memset(out,0,sizeof(*out)); out->p_id=p.pid; out->p_pid=p.parent; out->p_state=p.state;
        out->p_datasz=p.memory; out->p_pmodul=p.module_address; out->p_fcalls=p.calls-p.io_calls;
        out->p_icalls=p.io_calls; out->p_uticks=p.user_ticks; out->p_sticks=p.system_ticks; out->p_preemptions=p.preemptions;
#ifdef Q9_PROCESS_IS_KERNEL
        out->p_kernel=Q9_PROCESS_IS_KERNEL(&p);
#else
        out->p_kernel=!p.module_address;
#endif
        out->p_status=p.status; out->p_age_ticks=p.age_ticks; out->p_last=p.last_service;
        out->p_owner=p.owner; out->p_prior=p.priority; out->p_age=p.queue_age;
        out->p_rbytes=p.read_bytes; out->p_wbytes=p.written_bytes;
        memcpy(out->p_name,p.name,sizeof(out->p_name)); *size=sizeof(*out); return 0;
    }
}
error_code _os_sleep(u_int32 *ticks)
{
    if (!ticks) return 225;
    if (service(Q9A_SLEEP,*ticks,0).value) return 1;
    *ticks=0; return 0;
}

error_code _os9_sleep(u_int32 *ticks)
{
    return _os_sleep(ticks);
}

int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *p = a, *q = b;
    while (n--) { if (*p != *q) return (int)*p - *q; p++; q++; }
    return 0;
}
long strtol(const char *s, char **end, int base)
{
    const char *start = s; int negative = 0;
    while (*s == ' ' || *s == '\t') s++;
    if (*s == '-' || *s == '+') negative = *s++ == '-';
    char *tail; unsigned long value = strtoul(s, &tail, base);
    if (end) *end = tail == s ? (char *)start : tail;
    unsigned long maximum = (~0UL >> 1);
    if (value > maximum) return negative ? -((long)maximum) - 1 : (long)maximum;
    return negative ? -(long)value : (long)value;
}
error_code q9_module_open(const char *name, uint64_t *index, uint64_t *size)
{
    for (uint64_t i = 0;; i++) {
        struct q9a_module module;
        if (service(Q9A_MODULE, i, (uintptr_t)&module).value) return 1;
        const char *a = name, *b = module.name;
        /* Directory names are ASCII and matched without regard to case. */
        for (;;) {
            int x = *a++, y = *b++;
            if (x >= 'A' && x <= 'Z') x += 'a' - 'A';
            if (y >= 'A' && y <= 'Z') y += 'a' - 'A';
            if (x != y) break;
            if (!x) { *index = i; *size = module.size; return 0; }
        }
    }
}
error_code q9_module_read(uint64_t index, uint64_t offset, void *buffer, uint64_t size)
{
    struct q9a_module_read request = {index, offset, size, (uintptr_t)buffer};
    return service(Q9A_MODULE_READ, (uintptr_t)&request, 0).value ? 1 : 0;
}

size_t fwrite(const void *buffer,size_t size,size_t count,FILE *file)
{
    int fd=descriptor(file);if(fd<0 || !size || !count)return 0;
    if(count>SIZE_MAX/size){file_error[fd]=1;return 0;}
    size_t done=0,total=size*count;
    while(done<total) {
        int64_t n=put_out(fd,(const unsigned char *)buffer+done,total-done);
        if(n<=0){file_error[fd]=1;break;}done+=(size_t)n;
    }
    return done/size;
}
#include "runtime_heap.h"
char *strrchr(const char *s,int value)
{ const char *last=NULL; do { if(*s==(char)value)last=s; }while(*s++); return (char *)last; }
long atol(const char *s) { return strtol(s,NULL,10); }
int sprintf(char *out,const char *format,...)
{ va_list ap;va_start(ap,format);int n=format_output(NULL,out,SIZE_MAX,format,ap);va_end(ap);return n; }

char *strstr(const char *s,const char *needle) { size_t n=strlen(needle);if(!n) return (char *)s;for(;*s;s++) if(!strncmp(s,needle,n)) return (char *)s;return NULL; }
char *strncpy(char *d,const char *s,size_t n) { char *start=d;while(n--) { *d++=*s;if(*s) s++; }return start; }
char *strcat(char *d,const char *s) { strcpy(d+strlen(d),s);return d; }
char *strncat(char *d,const char *s,size_t n) { char *end=d+strlen(d);while(n-- && *s) *end++=*s++;*end=0;return d; }
void *memmove(void *d,const void *s,size_t n) { unsigned char *a=d;const unsigned char *b=s;if((uintptr_t)a>(uintptr_t)b) while(n) { n--;a[n]=b[n]; }else for(size_t i=0;i<n;i++) a[i]=b[i];return d; }
void qsort(void *base,size_t count,size_t size,int (*compare)(const void *,const void *))
{
    if(!size || count>SIZE_MAX/size) return;
    unsigned char *a=base;
    for(size_t gap=count/2;gap;gap/=2) for(size_t i=gap;i<count;i++)
        for(size_t j=i;j>=gap && compare(a+(j-gap)*size,a+j*size)>0;j-=gap)
            for(size_t b=0;b<size;b++) { unsigned char tmp=a[j*size+b];a[j*size+b]=a[(j-gap)*size+b];a[(j-gap)*size+b]=tmp; }
}

void *calloc(size_t count,size_t size)
{ if(count && size>SIZE_MAX/count)return NULL;void *p=malloc(count*size);if(p)memset(p,0,count*size);return p; }
void *realloc(void *p,size_t size)
{
    if(!p)return malloc(size);
    if(!size){free(p);return NULL;}
    size_t old=heap_size(p);
    if(old>=size)return p;
    void *next=malloc(size);if(next){memcpy(next,p,old);free(p);}return next;
}
void exit(int status)
{ (void)service(Q9A_EXIT,(unsigned)status,0);for(;;){} }

int fflush(FILE *file) { return file?ferror(file)?EOF:0:0; } /* writes are unbuffered */
void rewind(FILE *file) { if(!fseek(file,0,SEEK_SET)) { int fd=descriptor(file);file_error[fd]=0; } }
int puts(const char *s) { return fputs(s,stdout)<0?EOF:putchar('\r'); }
int remove(const char *path) { return _os_delete(path,0)?-1:0; }
/* Native rename is an operation on the common parent directory. A leaf target
 * means that same directory, as in the canonical OS-9 rename command. */
int rename(const char *old,const char *new)
{
    char parent[256],target_parent[256];
    struct q9a_rename names;
    const char *slash=strrchr(old,'/'),*leaf=slash?slash+1:old;
    size_t n=slash?(size_t)(slash-old):0;
    if(n>=sizeof(parent) || !*leaf || strlen(leaf)>=sizeof(names.old_name)) return -1;
    if(slash && !n) strcpy(parent,"/");else if(n) { memcpy(parent,old,n);parent[n]=0; }else strcpy(parent,".");
    slash=strrchr(new,'/');const char *dest=slash?slash+1:new;
    if(!*dest || strlen(dest)>=sizeof(names.new_name)) return -1;
    if(slash) {
        n=(size_t)(slash-new);if(n>=sizeof(target_parent)) return -1;
        if(!n) strcpy(target_parent,"/");else { memcpy(target_parent,new,n);target_parent[n]=0; }
        if(strcmp(parent,target_parent)) return -1;
    }
    strcpy(names.old_name,leaf);strcpy(names.new_name,dest);
    int64_t fd=service(Q9A_I_OPEN,(uintptr_t)parent,Q9A_MODE_DIR|3U).value;
    /* The native volumes open directories for reading only and still rename. */
    if(fd<0) fd=service(Q9A_I_OPEN,(uintptr_t)parent,Q9A_MODE_DIR|1U).value;
    if(fd<0) return -1;
    int64_t result=service4(Q9A_I_SETSTT,fd,Q9A_SS_RENAME,(uintptr_t)&names,sizeof(names)).value;
    int64_t closed=service(Q9A_I_CLOSE,fd,0).value;
    return result<0 || closed<0?-1:0;
}
int _os_setime(time_t seconds) { return seconds<0 || seconds>UINT32_MAX || service4(Q9A_STIME,seconds,1,0,0).value<0?-1:0; }
time_t mktime(struct tm *t)
{
    if(!t || t->tm_year<70 || t->tm_year>206 || t->tm_mon<0 || t->tm_mon>11 ||
       t->tm_hour<0 || t->tm_hour>23 || t->tm_min<0 || t->tm_min>59 || t->tm_sec<0 || t->tm_sec>59) return -1;
    static const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    unsigned year=t->tm_year+1900,leap=!(year%4) && (year%100 || !(year%400));
    if(t->tm_mday<1 || (unsigned)t->tm_mday>days[t->tm_mon]+(t->tm_mon==1?leap:0)) return -1;
    uint64_t total=0;
    for(unsigned y=1970;y<year;y++) total+=365+(!(y%4) && (y%100 || !(y%400)));
    for(int m=0;m<t->tm_mon;m++) total+=days[m]+(m==1?leap:0);
    total=(total+t->tm_mday-1)*86400+t->tm_hour*3600+t->tm_min*60+t->tm_sec;
    if(total>UINT32_MAX) return -1;
    time_t value=(time_t)total;struct tm *normalized=gmtime(&value);if(normalized) *t=*normalized;return (time_t)total;
}

/* Debug requests are validated in the kernel; no kernel pointers are exposed. */
#include <debug.h>
long q9_debug(struct q9a_debug_request *request)
{ return (long)service(Q9A_DEBUG,(uintptr_t)request,sizeof(*request)).value; }
long q9_debug_reap(unsigned int pid)
{ return (long)service(Q9A_WAIT,pid,Q9A_WAIT_NOHANG).value; }

long q9_debug_readline(char *line,unsigned long capacity)
{
    if(capacity<2 || capacity>4096) return -225;
    int64_t n=service3(Q9A_I_READLN,0,(uintptr_t)line,capacity-1).value;
    if(n>0) line[n]=0;else line[0]=0;
    return (long)n;
}

int vsnprintf(char *out,size_t size,const char *format,va_list args)
{ return format_output(NULL,out,size,format,args); }
int snprintf(char *out,size_t size,const char *format,...)
{ va_list ap;va_start(ap,format);int n=format_output(NULL,out,size,format,ap);va_end(ap);return n; }

void *memchr(const void *data, int value, size_t size)
{ const unsigned char *p=data; while(size--) { if(*p==(unsigned char)value)return (void *)p; ++p; } return NULL; }
