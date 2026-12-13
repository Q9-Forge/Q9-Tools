/* Native service ABI. Include after the register entry functions. */
#include "line_io.h"

/* Device table tokens are opaque and may survive the attaching process. */
void *attach(const char *name, int mode)
{
    int64_t id = service(Q9A_I_ATTACH, (uintptr_t)name, (unsigned)mode).value;
    return id > 0 ? (void *)(uintptr_t)id : NULL;
}
int detach(void *device)
{
    return (int)service(Q9A_I_DETACH, (uintptr_t)device, 0).value;
}

int q9_device_next(u_int32 cursor, struct q9a_device_info *record)
{
    return (int)service(Q9A_DEVICE, cursor, (uintptr_t)record).value;
}

int q9_path_report(u_int32 path, struct q9a_path_info *record, u_int32 kind, u_int32 after)
{
    return (int)service4(Q9A_PATH_REPORT, path, (uintptr_t)record, kind, after).value;
}
error_code _os_gs_size(u_int32 path, u_int32 *size)
{
    if (!size) return 225;
    int64_t n = service(Q9A_I_GETSTT, path, Q9A_SS_SIZE).value;
    if (n < 0) return (error_code)-n;
    *size = (u_int32)n;
    return 0;
}
