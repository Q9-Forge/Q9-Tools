/* rdump: display the fixed header of a ROF object. */
#include <stdio.h>
#include <string.h>
#include "../../include/q9_rof.h"

static int show_record(FILE *file, long end, int little, const char *label)
{
    unsigned char record[6];
    if (ftell(file) < 0 || end - ftell(file) < 6 || fread(record, 1, 6, file) != 6) return 1;
    printf("  %s type=$%04x offset=$%08lx\015", label,
           q9_mget16(record, little), q9_mget32(record + 2, little));
    return 0;
}

static int show_tables(FILE *file, long end, struct q9_rof_header *header)
{
    char name[128];
    unsigned long i, j, count;
    int width = header->series == 9 && header->little ? 2 : 4;
    if (fseek(file, header->globals_at, SEEK_SET)) return 1;
    printf("Global symbols: %lu\015", header->globals);
    for (i = 0; i < header->globals; ++i) {
        if (q9_rof_name(file, end, name, sizeof name) || show_record(file, end, header->little, name)) return 1;
    }
    if (fseek(file, header->externals_at, SEEK_SET)) return 1;
    printf("External symbols: %lu\015", header->externals);
    for (i = 0; i < header->externals; ++i) {
        if (q9_rof_name(file, end, name, sizeof name) ||
            q9_rof_count(file, width, header->little, end, &count)) return 1;
        printf("  %s: %lu references\015", name, count);
        for (j = 0; j < count; ++j)
            if (show_record(file, end, header->little, "external")) return 1;
    }
    if (fseek(file, header->locals_at, SEEK_SET)) return 1;
    printf("Local references: %lu\015", header->locals);
    for (i = 0; i < header->locals; ++i)
        if (show_record(file, end, header->little, "local")) return 1;
    return 0;
}

int main(int argc, char **argv)
{
    FILE *file;
    struct q9_rof_header header;
    char name[128];
    long end, next;
    int count = 0;

    if (argc == 2 && strcmp(argv[1], "-?") == 0) {       /* help: standard output, status 0 */
        fputs("Usage: rdump <rof-file>\015", stdout);
        return 0;
    }
    if (argc != 2) {
        fputs("Usage: rdump <rof-file>\015", stderr);
        return 1;
    }
    file = fopen(argv[1], "rb");
    if (!file) {
        fprintf(stderr, "rdump: cannot open '%s'\015", argv[1]);
        return 1;
    }
    if (fseek(file, 0, SEEK_END) || (end = ftell(file)) <= 0 || fseek(file, 0, SEEK_SET)) {
        fclose(file);
        return 1;
    }
    while (ftell(file) < end) {
        if (q9_rof_member(file, end, &header, name, sizeof name)) {
            fprintf(stderr, "rdump: invalid or unsupported ROF member in '%s'\015", argv[1]);
            fclose(file);
            return 1;
        }
        ++count;
        printf("Member: %s  Series: %u  Type/language: $%04x  Edition: %u\015",
               name, header.series, header.type, header.edition);
        printf("Code: %lu  Initialized data: %lu  BSS: %lu  Stack: %lu\015",
               header.code, header.data, header.bss, header.stack);
        next = ftell(file);
        if (show_tables(file, next, &header) || fseek(file, next, SEEK_SET)) {
            fclose(file);
            return 1;
        }
    }
    fclose(file);
    printf("Members: %d\015", count);
    return 0;
}
