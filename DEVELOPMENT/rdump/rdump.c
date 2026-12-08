/* rdump: display the fixed header of a ROF object. */
#include <stdio.h>
#include "../../include/q9_rof.h"

int main(int argc, char **argv)
{
    FILE *file;
    struct q9_rof_header header;
    char name[128];
    long end;
    int count = 0;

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
    }
    fclose(file);
    printf("Members: %d\015", count);
    return 0;
}
