//-------------------------------------------------------------------------------------------------
// File:         ident_native64.h
//
// Description:  Native module reader and report helpers for ident (ARM64, RV64 and the ESP32
//               resident modules, which share the 88-byte little-endian header).
// Owner:        cla / afoe
// Version:      0.12
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-05| 0.11| Add coding-rule header and fixed-width module values                       | luc
// 26-12-11| 0.12| ESP32 again: sync $5854 and Xtensa obj (lost in merge 0468d11)           | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdint.h>
struct ident_options { int memory, quick, silent, hex; };

#include "../../include/q9_module_ident.h"
//-------------------------------------------------------------------------------------------------
// Function:     ident_resident_read
// Description:  Read bytes from a resident Q9-System module.
// Parameter:    void *ctx                            pointer to the module index
//               uint32_t offset                      module byte offset
//               void *buffer                         destination buffer
//               unsigned int count                   bytes to read
// Return:       int                                   nonzero when the read fails
//-------------------------------------------------------------------------------------------------
static int ident_resident_read(void *ctx, uint32_t offset, void *buffer, unsigned int count)
{
    return q9_module_read(*(uint64_t *)ctx, offset, buffer, count) != 0;
}

//-------------------------------------------------------------------------------------------------
// Function:     ident_number
// Description:  Print one module value in hexadecimal and decimal form.
// Parameter:    const char *label                    report label
//               uint32_t value                       value to print
//               int hex                              print hexadecimal only
// Return:       void                                  no return
//-------------------------------------------------------------------------------------------------
static void ident_number(const char *label, uint32_t value, int hex)
{
    if (hex) printf("%-16s $%X\015", label, (unsigned int)value);
    else printf("%-16s $%X #%u\015", label, (unsigned int)value, (unsigned int)value);
}

//-------------------------------------------------------------------------------------------------
// Function:     ident_language
// Description:  Return the display name for a module language code.
// Parameter:    unsigned int language                language code
// Return:       const char *                         language name
//-------------------------------------------------------------------------------------------------
static const char *ident_language(unsigned int language)
{
    switch (language) {
    case 0: return "Unspecified";
#if defined(Q9_IDENT_RISCV64)
    case 1: return "RISC-V 64 obj"; /* all resident code uses the RV64 Q9 boot ABI */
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

//-------------------------------------------------------------------------------------------------
// Function:     identify_resident
// Description:  Read and report one resident Q9-System module.
// Parameter:    const char *path                     module name
//               const struct ident_options *options   report options
// Return:       int                                   zero when validation succeeds
//-------------------------------------------------------------------------------------------------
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
    if (q9_ident_parse(ident_resident_read, &index, (uint32_t)size, &parsed)) goto invalid;
#if defined(Q9_IDENT_RISCV64)
    if (header[0] != 0x52 || header[1] != 0x56 || get32(header + 4, 1) != size) goto invalid;
#elif defined(__Q9_XTENSA__)
    if (header[0] != 0x54 || header[1] != 0x58 || get32(header + 4, 1) != size) goto invalid;
#else
    if (header[0] != 0x79 || header[1] != 0xff || get32(header + 4, 1) != size) goto invalid;
#endif
    uint32_t name_offset = get32(header + 12, 1);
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
    uint32_t stored_crc = parsed.crc;
    unsigned int type_lang = get16(header + 18, 1), attr_rev = get16(header + 20, 1);
    unsigned int edition = get16(header + 22, 1), access = get16(header + 16, 1);
    if (options->silent && good_crc) return good_parity ? 0 : 1;
    if (options->quick || options->silent) {
        printf("%5u $%04X $%04X $%06X %c %s\015", edition, type_lang, attr_rev,
               (unsigned int)stored_crc, good_crc && good_parity ? '.' : '?', name);
    } else {
        printf("Header for:      %s\015", name);
        ident_number("Module size:", (uint32_t)size, options->hex);
        uint32_t owner = get32(header + 8, 1);
        printf("Owner:           %u.%u\015", (unsigned int)(owner >> 16), (unsigned int)(owner & UINT32_C(65535)));
        printf("Module CRC:      $%06X %s CRC\015", (unsigned int)stored_crc, good_crc ? "Good" : "Bad");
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

struct ident_file_source { FILE *file; uint32_t base; };
//-------------------------------------------------------------------------------------------------
// Function:     ident_file_read
// Description:  Read bytes from the current input file.
// Parameter:    void *ctx                            pointer to the file source
//               uint32_t offset                      file byte offset
//               void *buffer                         destination buffer
//               unsigned int count                   bytes to read
// Return:       int                                   nonzero when the read fails
//-------------------------------------------------------------------------------------------------
static int ident_file_read(void *ctx, uint32_t offset, void *buffer, unsigned int count)
{
    struct ident_file_source *source = ctx;
    return fseek(source->file, (long)(source->base + offset), SEEK_SET) ||
           fread(buffer, 1, count, source->file) != count;
}
//-------------------------------------------------------------------------------------------------
// Function:     ident_file_report
// Description:  Print parsed module fields from a file.
// Parameter:    struct q9_ident_info parsed            parsed module data
//               const struct ident_options *options   report options
// Return:       int                                   zero when checks pass
//-------------------------------------------------------------------------------------------------
static int ident_file_report(struct q9_ident_info parsed, const struct ident_options *options)
{
    if (options->silent && parsed.good_crc) return parsed.good_parity ? 0 : 1;
    if (options->quick || options->silent) {
        printf("%5u $%04X $%04X $%06X %c %s\015", parsed.edition, parsed.type_lang, parsed.attr_rev,
               (unsigned int)parsed.crc, parsed.good_crc && parsed.good_parity ? '.' : '?', parsed.name);
    } else {
        printf("Format:          %s\015Header for:      %s\015", parsed.format, parsed.name);
        ident_number("Module size:", parsed.size, options->hex);
        printf("Owner:           %u.%u\015", (unsigned int)(parsed.owner >> 16), (unsigned int)(parsed.owner & UINT32_C(65535)));
        printf("Module CRC:      $%06X %s CRC\015", (unsigned int)parsed.crc, parsed.good_crc ? "Good" : "Bad");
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

//-------------------------------------------------------------------------------------------------
// Function:     identify_file
// Description:  Scan and report all modules in one file.
// Parameter:    const char *path                     input path
//               const struct ident_options *options   report options
// Return:       int                                   zero when every module passes checks
//-------------------------------------------------------------------------------------------------
static int identify_file(const char *path, const struct ident_options *options)
{
    FILE *file = fopen(path, "rb");
    int64_t extent;
    int status = 0;
    struct ident_file_source source;
    source.file = file;
    source.base = 0;
    if (!file) { fprintf(stderr, "ident: unable to open '%s'\015", path); return 1; }
    status = identify_other(file, path, options->quick);
    if (status >= 0) { if (fclose(file)) status = 1; return status; }
    status = 0;
    if (fseek(file, 0, SEEK_END) || (extent = (int64_t)ftell(file)) <= 0 || (uint64_t)extent > UINT32_MAX) {
        fprintf(stderr, "ident: empty or unreadable file '%s'\015", path);
        status = 1;
    } else while (source.base < (uint32_t)extent) {
        struct q9_ident_info parsed;
        uint32_t remaining = (uint32_t)extent - source.base;
        if (q9_ident_parse(ident_file_read, &source, remaining, &parsed) ||
            !parsed.size || parsed.size > remaining) {
            fprintf(stderr, "ident: incomplete or invalid module '%s' at offset $%X\015", path,
                    (unsigned int)source.base);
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
    /* Parse all options first; Q9-System permits options after names. */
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
