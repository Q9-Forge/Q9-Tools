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

/* Set the modification time of an open file or directory. */
error_code q9_set_file_time(path_id path, const struct tm *when)
{
    struct q9a_file_time t = {(uint16_t)(when->tm_year + 1900), (uint8_t)(when->tm_mon + 1),
        (uint8_t)when->tm_mday, (uint8_t)when->tm_hour, (uint8_t)when->tm_min,
        (uint8_t)when->tm_sec, 0};
    int64_t n = service4(Q9A_I_SETSTT, path, Q9A_SS_FILE_TIME, (uintptr_t)&t, sizeof t).value;
    return n < 0 ? (error_code)-n : 0;
}

/* Change the permissions of a file or directory. */
int chmod(const char *name, int mode)
{
    path_id path;
    if (_os_open(name, FAM_READ, &path) && _os_open(name, FAM_READ | FAM_DIR, &path)) return -1;
    error_code error = _os_ss_attr(path, (u_int32)mode);
    return _os_close(path) || error ? -1 : 0;
}

/* Walk the NAME=value items the shell appends to the parameters, starting with
 * a cursor of zero. The text is not terminated. NULL after the last item. */
const char *q9_environment(u_int32 *cursor, u_int32 *length)
{
    struct q9_runtime_state *st = runtime_state();
    const unsigned char *p = (const unsigned char *)st->params;
    u_int32 size = st->param_size, end = size, i;
    if (!p) return NULL;
    for (i = 0; i + 6U <= size; ++i)
        if (p[i] == 0xFCU && !p[i + 1U] && (((u_int32)p[i + 2U] << 24) | ((u_int32)p[i + 3U] << 16) |
            ((u_int32)p[i + 4U] << 8) | p[i + 5U]) == i + 6U && i + 6U < size) { end = i; break; }
    if (end == size) return NULL;
    i = *cursor;
    if (!i) while (i < end && p[i] && p[i] != '\r') ++i; /* the command line itself */
    for (;;) {
        while (i < end && (p[i] == ' ' || !p[i] || p[i] == '\r')) ++i;
        if (i >= end) return NULL;
        u_int32 start = i, named = 0;
        while (i < end && p[i] != ' ' && p[i] && p[i] != '\r') if (p[i++] == '=') named = 1;
        *cursor = i;
        if (!named) continue;
        *length = i - start;
        return (const char *)p + start;
    }
}
