#ifndef Q9_ARM64_STAT_H
#define Q9_ARM64_STAT_H
#include <types.h>
#define S_IREAD 1U
#define S_IWRITE 2U
#define S_IEXEC 4U
#define S_IGREAD 0x10U
#define S_IGWRITE 0x20U
#define S_IGEXEC 0x40U
#define S_IOREAD 0x100U
#define S_IOWRITE 0x200U
#define S_IOEXEC 0x400U
#define S_IFDIR 0x8000U
/* Minimal stat view used by the canonical makdir utility, not a POSIX ABI. */
struct stat { u_int32 st_mode, st_size; };
int stat(const char *, struct stat *);
int q9_stat_mode(const char *, u_int32, struct stat *);
#endif
