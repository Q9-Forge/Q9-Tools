#ifndef Q9_TOOLS_STAT_H
#define Q9_TOOLS_STAT_H
#include <types.h>
#include <time.h>
#define S_IREAD 1U
#define S_IWRITE 2U
#define S_IEXEC 4U
#define S_IGREAD 0x10U
#define S_IGWRITE 0x20U
#define S_IGEXEC 0x40U
#define S_IOREAD 0x100U
#define S_IOWRITE 0x200U
#define S_IOEXEC 0x400U
#define S_ISHARE 0x4000U
#define S_IFDIR 0x8000U
/* What the file descriptor of a path tells: classic RBF (attributes, owner group.user, date to
 * the minute, links, size) or OS-9000 RBF (permission word, owner, modification time). st_ino
 * is 0: the descriptor address is known from the directory entry (readdir), not from the path. */
struct stat {
    u_int32 st_mode, st_size;
    time_t st_mtime;
    u_int32 st_ino;
    u_int16 st_uid, st_gid, st_nlink;
};
int stat(const char *, struct stat *);
int q9_stat_mode(const char *, u_int32, struct stat *);
#endif
