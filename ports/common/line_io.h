static error_code line_io(unsigned code, path_id path, const void *buffer, u_int32 *count)
{
    if (!count) return 225;
    int64_t n = service3(code, path, (uintptr_t)buffer, *count).value;
    if (n < 0) { *count = 0; return (error_code)-n; }
    *count = (u_int32)n;
    return 0;
}
error_code _os_readln(path_id path, void *buffer, u_int32 *count)
{
    return line_io(Q9A_I_READLN, path, buffer, count);
}
error_code _os_writln(path_id path, const void *buffer, u_int32 *count)
{
    return line_io(Q9A_I_WRITLN, path, buffer, count);
}
