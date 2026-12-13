#ifndef Q9_TOOLS_MODES_H
#define Q9_TOOLS_MODES_H
#include <types.h>
typedef u_int32 path_id;
#define FAM_READ 1U
#define FAM_ATTACH_LOOKUP 0x100U
#define FAM_ATTACH_ENSURE 0x200U
#define FAM_WRITE 2U
#define FAM_EXEC 4U
#define FAM_SHARE 0x40U
#define FAM_DIR 0x80U
#define FAM_SIZE 0x2000U
struct q9_directory_paths { char data[256], execution[256]; };
error_code _os_alias(const char *,const char *);
error_code _os_rdalst(char *,u_int32 *);
error_code q9_get_directories(struct q9_directory_paths *);
error_code _os_chgdir(const char *, u_int32);
error_code _os_seek(path_id, u_int32);
error_code _os_open(const char *, u_int32, path_id *);
error_code _os_read(path_id, void *, u_int32 *);
error_code _os_readln(path_id, void *, u_int32 *);
error_code _os_writln(path_id, const void *, u_int32 *);
error_code _os_delete(const char *, u_int32);
error_code _os_close(path_id);
error_code _os_gs_ready(path_id, u_int32 *);
int isatty(int);
/* Permission bits as in the OS-9 modes.h; the runtime ports use the layout of UNIX/stat.h. */
#include <UNIX/stat.h>
#endif
