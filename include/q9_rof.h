/* Shared ROF fixed-header reader. Values are decoded from disk bytes. */
#ifndef Q9_ROF_H
#define Q9_ROF_H

#include <stdio.h>

struct q9_rof_header {
    unsigned int series;
    unsigned int type;
    unsigned int edition;
    unsigned long code, data, bss, stack, remote_data, debug;
    unsigned long globals, externals, locals;
    long globals_at, externals_at, locals_at;
    int little;
};

static unsigned int q9_rof_u16(const unsigned char *p, int little)
{
    if (little) return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
    return ((unsigned int)p[0] << 8) | p[1];
}

static unsigned long q9_rof_u32(const unsigned char *p, int little)
{
    if (little)
        return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
               ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
    return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) |
           ((unsigned long)p[2] << 8) | p[3];
}

/* Return 0 for a supported header, -1 for another format, 1 for an error. */
static int q9_rof_read_header(FILE *file, struct q9_rof_header *header)
{
    unsigned char bytes[56];
    size_t count;
    unsigned int be_series, le_series;
    count = fread(bytes, 1, sizeof bytes, file);
    if (count < 4 || bytes[0] != 0xde || bytes[1] != 0xad ||
        bytes[2] != 0xfa || bytes[3] != 0xce) return -1;
    if (count < sizeof bytes) return 1;
    be_series = q9_rof_u16(bytes + 10, 0);
    le_series = q9_rof_u16(bytes + 10, 1);
    if (be_series != 999 && be_series != 249 && le_series != 9 && le_series != 0xe9)
        return 1;
    header->little = be_series != 999 && (le_series == 9 || le_series == 0xe9);
    header->series = header->little ? le_series : be_series;
    header->type = q9_rof_u16(bytes + 4, 0);
    header->edition = q9_rof_u16(bytes + 18, header->little);
    header->bss = q9_rof_u32(bytes + 20, header->little);
    header->data = q9_rof_u32(bytes + 24, header->little);
    header->code = q9_rof_u32(bytes + 28, header->little);
    header->stack = q9_rof_u32(bytes + 32, header->little);
    header->remote_data = q9_rof_u32(bytes + 48, header->little);
    header->debug = q9_rof_u32(bytes + 52, header->little);
    return 0;
}

/* Helpers consume bounded fields without trusting counts or seek beyond EOF. */
static int q9_rof_skip(FILE *file, unsigned long bytes, long end)
{
    long at = ftell(file);
    if (at < 0 || at > end || bytes > (unsigned long)(end - at)) return 1;
    return fseek(file, (long)bytes, SEEK_CUR) != 0;
}

static int q9_rof_name(FILE *file, long end, char *name, unsigned int size)
{
    unsigned int n = 0;
    int c;
    while (ftell(file) >= 0 && ftell(file) < end) {
        c = fgetc(file);
        if (c == EOF) return 1;
        if (!c) { if (size) name[n] = 0; return 0; }
        if (size) {
            if (n + 1 >= size) return 1;
            name[n++] = (char)c;
        }
    }
    return 1;
}

static int q9_rof_count(FILE *file, int width, int little, long end, unsigned long *value)
{
    unsigned char bytes[4];
    if (ftell(file) < 0 || end - ftell(file) < width ||
        fread(bytes, 1, width, file) != (size_t)width) return 1;
    *value = width == 2 ? q9_rof_u16(bytes, little) : q9_rof_u32(bytes, little);
    return 0;
}

/* Parse one member, leaving the stream at the next member. */
static int q9_rof_member(FILE *file, long end, struct q9_rof_header *header,
                         char *name, unsigned int name_size)
{
    unsigned long count, i, refs;
    int width;
    if (q9_rof_read_header(file, header)) return 1;
    width = header->series == 9 && header->little ? 2 : 4;
    if (header->series == 0xe9 && header->little && q9_rof_skip(file, 4, end)) return 1;
    if (q9_rof_name(file, end, name, name_size) ||
        q9_rof_count(file, width, header->little, end, &count)) return 1;
    header->globals = count;
    header->globals_at = ftell(file);
    if (count > (unsigned long)(end - ftell(file)) / 7) return 1;
    for (i = 0; i < count; ++i)
        if (q9_rof_name(file, end, 0, 0) || q9_rof_skip(file, 6, end)) return 1;
    if (q9_rof_skip(file, header->code, end) || q9_rof_skip(file, header->data, end)) return 1;
    if (header->series != 249 &&
        (q9_rof_skip(file, header->remote_data, end) || q9_rof_skip(file, header->debug, end))) return 1;
    if (q9_rof_count(file, width, header->little, end, &count)) return 1;
    header->externals = count;
    header->externals_at = ftell(file);
    if (count > (unsigned long)(end - ftell(file)) / (1 + width)) return 1;
    for (i = 0; i < count; ++i) {
        if (q9_rof_name(file, end, 0, 0) ||
            q9_rof_count(file, width, header->little, end, &refs)) return 1;
        if (refs > (unsigned long)(end - ftell(file)) / 6 || q9_rof_skip(file, refs * 6, end)) return 1;
    }
    if (q9_rof_count(file, width, header->little, end, &count)) return 1;
    header->locals = count;
    header->locals_at = ftell(file);
    if (count > (unsigned long)(end - ftell(file)) / 6 || q9_rof_skip(file, count * 6, end)) return 1;
    if (header->series == 999) {
        if (q9_rof_count(file, 4, 0, end, &count) || count != 0) return 1;
    } else {
        if (q9_rof_skip(file, 16, end)) return 1;
        if (header->series == 249 && q9_rof_skip(file, header->debug, end)) return 1;
    }
    return 0;
}
#endif
