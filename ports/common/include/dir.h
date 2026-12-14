#ifndef Q9_TOOLS_DIR_H
#define Q9_TOOLS_DIR_H
#include <types.h>
/* Directory reading of the OS-9 C library: records of classic RBF (32 bytes) and OS-9000 RBF
 * (64 bytes) are read through the directory path; "." and ".." are returned as well. */
#define Q9_DIR_NAME_MAX 44      /* longest name (OS-9000: 43 characters) with NUL */
struct direct { u_int32 d_addr; char d_name[Q9_DIR_NAME_MAX]; };   /* d_addr: FD address */
#define d_ino d_addr
typedef struct q9_dir DIR;
DIR *opendir(const char *);
struct direct *readdir(DIR *);
int closedir(DIR *);
#endif
