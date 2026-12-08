/* Resident-module source adapter and portable OS-9 ident report for ARM64.
 * Included by canonical ident.c; other target profiles keep their existing implementation. */
struct ident_options { int memory, quick, silent, hex; };

#include "../../include/q9_module_ident.h"
static int ident_resident_read(void *ctx, unsigned long offset, void *buffer, unsigned int count)
{
    return q9_module_read(*(uint64_t *)ctx, offset, buffer, count) != 0;
}

static void ident_number(const char *label, unsigned long value, int hex)
{
    if (hex) printf("%-16s $%lX\015", label, value);
    else printf("%-16s $%lX #%lu\015", label, value, value);
}

static const char *ident_language(unsigned int language)
{
    switch (language) {
    case 0: return "Unspecified";
#ifdef __Q9_X86__
    case 1: return "x86 obj";
#elif defined(__Q9_XTENSA__)
    case 1: return "Xtensa obj";
#else
    case 1: return "AArch64 obj"; /* all resident code was validated for the Q9 boot ABI */
#endif
    case 2: return "Basic I-code";
    case 3: return "Pascal P-code";
    case 4: return "C I-code";
    case 5: return "Cobol I-code";
    case 6: return "Fortran";
    default: return "Unknown language";
    }
}

static int identify_resident(const char *path, const struct ident_options *options)
{
    uint64_t index, size;
    unsigned char header[88];
    struct q9_ident_info parsed;
    char name[64], permissions[17];

    if (q9_module_open(path, &index, &size)) {
        fprintf(stderr, "ident: module '%s' not found\015", path); return 1;
    }
    if (size < sizeof(header) + 4 || size > UINT32_MAX ||
        q9_module_read(index, 0, header, sizeof(header))) goto invalid;
    if (q9_ident_parse(ident_resident_read, &index, (unsigned long)size, &parsed)) goto invalid;
#ifdef __Q9_X86__
    if (header[0] != 0xfc || header[1] != 0x4a || get32(header + 4, 1) != size) goto invalid;
#elif defined(__Q9_XTENSA__)
    if (header[0] != 0x54 || header[1] != 0x58 || get32(header + 4, 1) != size) goto invalid;
#else
    if (header[0] != 0x79 || header[1] != 0xff || get32(header + 4, 1) != size) goto invalid;
#endif
    unsigned long name_offset = get32(header + 12, 1);
    if (name_offset < sizeof(header) || name_offset >= size - 4) goto invalid;
    unsigned int length = 0;
    for (;;) {
        unsigned char byte;
        if (name_offset + length >= size - 4 || length == sizeof(name) - 1 ||
            q9_module_read(index, name_offset + length, &byte, 1)) goto invalid;
        name[length] = (char)byte;
        if (!byte) break;
        length++;
    }
    int good_crc = parsed.good_crc;
    int good_parity = parsed.good_parity;
    unsigned long stored_crc = parsed.crc;
    unsigned int type_lang = get16(header + 18, 1), attr_rev = get16(header + 20, 1);
    unsigned int edition = get16(header + 22, 1), access = get16(header + 16, 1);
    if (options->silent && good_crc) return good_parity ? 0 : 1;
    if (options->quick || options->silent) {
        printf("%5u $%04X $%04X $%06lX %c %s\015", edition, type_lang, attr_rev,
               stored_crc, good_crc && good_parity ? '.' : '?', name);
    } else {
        printf("Header for:      %s\015", name);
        ident_number("Module size:", (unsigned long)size, options->hex);
        unsigned long owner = get32(header + 8, 1);
        printf("Owner:           %lu.%lu\015", owner >> 16, owner & 65535UL);
        printf("Module CRC:      $%06lX %s CRC\015", stored_crc, good_crc ? "Good" : "Bad");
        printf("Header parity:   $%04X %s parity\015", get16(header + 86, 1), good_parity ? "Good" : "Bad");
        ident_number("Edition:", edition, options->hex);
        printf("Ty/La At/Rev:    $%04X $%04X\015", type_lang, attr_rev);
        for (unsigned int i = 0; i < 16; i++) {
            unsigned int bit = 15 - i;
            permissions[i] = !(access & (1U << bit)) ? '-' : bit >= 12 || bit % 4 == 3 ? '?' :
                             bit % 4 == 2 ? 'e' : bit % 4 == 1 ? 'w' : 'r';
        }
        permissions[16] = 0;
        printf("Permission:      $%03X %s\015", access, permissions);
        if ((type_lang >> 8) == 15) {
            ident_number("Descriptor off:", get32(header + 36, 1), options->hex);
        } else if (get32(header + 36, 1)) {
            ident_number("Exec. off:", get32(header + 36, 1), options->hex);
            ident_number("Data size:", get32(header + 44, 1), options->hex);
            ident_number("Stack size:", get32(header + 48, 1), options->hex);
            ident_number("Init. data off:", get32(header + 52, 1), options->hex);
            ident_number("Data ref. off:", get32(header + 56, 1), options->hex);
        }
        printf("%s mod, %s", type_name(type_lang >> 8), ident_language(type_lang & 255));
        if (attr_rev & 0x8000) fputs(", Sharable", stdout);
        if (attr_rev & 0x4000) fputs(", Sticky", stdout);
        if (attr_rev & 0x2000) fputs(", System state", stdout);
        putchar('\015');
        putchar('\015');
    }
    return good_crc && good_parity ? 0 : 1;
invalid:
    fprintf(stderr, "ident: incomplete or invalid module '%s'\015", path); return 1;
}

struct ident_file_source { FILE *file; unsigned long base; };
static int ident_file_read(void *ctx, unsigned long offset, void *buffer, unsigned int count)
{
    struct ident_file_source *source = ctx;
    return fseek(source->file, (long)(source->base + offset), SEEK_SET) ||
           fread(buffer, 1, count, source->file) != count;
}
static int ident_file_report(struct q9_ident_info parsed, const struct ident_options *options)
{
    if (options->silent && parsed.good_crc) return parsed.good_parity ? 0 : 1;
    if (options->quick || options->silent) {
        printf("%5u $%04X $%04X $%06lX %c %s\015", parsed.edition, parsed.type_lang, parsed.attr_rev,
               parsed.crc, parsed.good_crc && parsed.good_parity ? '.' : '?', parsed.name);
    } else {
        printf("Format:          %s\015Header for:      %s\015", parsed.format, parsed.name);
        ident_number("Module size:", parsed.size, options->hex);
        printf("Owner:           %lu.%lu\015", parsed.owner >> 16, parsed.owner & 65535UL);
        printf("Module CRC:      $%06lX %s CRC\015", parsed.crc, parsed.good_crc ? "Good" : "Bad");
        printf("Header parity:   %s parity\015", parsed.good_parity ? "Good" : "Bad");
        ident_number("Edition:", parsed.edition, options->hex);
        printf("Ty/La At/Rev:    $%04X $%04X\015", parsed.type_lang, parsed.attr_rev);
        printf("Permission:      $%03X\015", parsed.access);
        if ((parsed.type_lang >> 8) == 15) {
            ident_number("Descriptor off:", parsed.exec, options->hex);
        } else if (parsed.exec) {
            ident_number("Exec. off:", parsed.exec, options->hex);
            ident_number("Data size:", parsed.data, options->hex);
            ident_number("Stack size:", parsed.stack, options->hex);
        }
        putchar('\015');
    }
    return parsed.good_crc && parsed.good_parity ? 0 : 1;
}

static int identify_file(const char *path, const struct ident_options *options)
{
    FILE *file = fopen(path, "rb");
    long extent;
    int status = 0;
    struct ident_file_source source = {file, 0};
    if (!file) { fprintf(stderr, "ident: unable to open '%s'\015", path); return 1; }
    if (fseek(file, 0, SEEK_END) || (extent = ftell(file)) <= 0) {
        fprintf(stderr, "ident: empty or unreadable file '%s'\015", path);
        status = 1;
    } else while (source.base < (unsigned long)extent) {
        struct q9_ident_info parsed;
        unsigned long remaining = (unsigned long)extent - source.base;
        if (q9_ident_parse(ident_file_read, &source, remaining, &parsed) ||
            !parsed.size || parsed.size > remaining) {
            fprintf(stderr, "ident: incomplete or invalid module '%s' at offset $%lX\015", path, source.base);
            status = 1;
            break;
        }
        status |= ident_file_report(parsed, options);
        source.base += parsed.size;
    }
    if (fclose(file)) status = 1;
    return status;
}

int main(int argc, char **argv)
{
    struct ident_options options = {0, 0, 0, 0};
    unsigned int names = 0;
    /* Parse the complete option set first: OS-9 permits options after names. */
    for (int i = 1; i < argc; i++) {
        const char *option = argv[i];
        if (*option != '-') { names++; continue; }
        if (!option[1]) { fputs("ident: empty option\015", stderr); return 1; }
        while (*++option) {
            if (*option == '?') { usage(); return 0; }
            if (*option == 'm') options.memory = 1;
            else if (*option == 'q') options.quick = 1;
            else if (*option == 's') options.silent = 1;
            else if (*option == 'h') options.hex = 1;
            else { fprintf(stderr, "ident: unsupported option '%c'\015", *option); return 1; }
        }
    }
    if (!names) { fputs("ident: missing module names\015", stderr); return 1; }
    int status = 0;
    for (int i = 1; i < argc; i++)
        if (*argv[i] != '-') status |= options.memory ? identify_resident(argv[i], &options) : identify_file(argv[i], &options);
    return status;
}
