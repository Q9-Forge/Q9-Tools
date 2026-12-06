//-------------------------------------------------------------------------------------------------
// File:        ident.c
//
// Description: Display Q9-System module header information and recognize object formats.
// Owner:       afoe / cla
// Version:     0.14
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-04| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Reword usage and diagnostic messages                                     | gud
// 26-12-05| 0.13| Use fixed-width module offsets and values                                 | luc
// 26-12-06| 0.14| Build again with the Q9 C library: UINT32_C fallback, file size check     | cla
//         |     | without 64-bit types                                                     |
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#ifndef __Q9_ARM64__
#ifndef UINT32_C
// The stdint.h of the Q9 C library has no constant macros yet; the module parser needs this one.
#define UINT32_C(value) ((uint32_t)(value##U))
#endif
#include "../../include/q9_module_ident.h"
#else
#include <module.h>
#endif

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    ident [<opts>] {<file> [<opts>]}\015", stdout);
    fputs("Purpose:  show module header fields and object formats\015", stdout);
#ifdef __Q9_ARM64__
    fputs("     -m        inspect resident modules\015", stdout);
    fputs("     -h        print numeric fields in hexadecimal\015", stdout);
    fputs("     -s        quick output only for modules with bad CRCs\015", stdout);
#else
    fputs("     -z=<file> read module paths from <file>\015", stdout);
    fputs("     -z        read module paths from standard input\015", stdout);
#endif
    fputs("     -q        single-line summary output\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    type_name
// Description: Return the short name of a module type (upper nibble of the type/language byte).
// Parameter:   unsigned int type                       module type 0..15
// Return:      const char *                            type name, "?" if unknown
//-------------------------------------------------------------------------------------------------
static const char *type_name(unsigned int type)
{
    switch (type) {
    case 0: return "Any";
    case 1: return "Prog";
    case 2: return "Subr";
    case 3: return "Multi";
    case 4: return "Data";
    case 5: return "CData";
    case 6: return "CData";
    case 7: return "?";
    case 8: return "?";
    case 9: return "?";
    case 10: return "?";
    case 11: return "Trap";
    case 12: return "Sys";
    case 13: return "FMan";
    case 14: return "Drvr";
    case 15: return "Desc";
    default: return "?";
    }
}

#ifdef __Q9_ARM64__
//-------------------------------------------------------------------------------------------------
// Function:    get32
// Description: Read a 32-bit value in the given byte order.
// Parameter:   const unsigned char *p                  pointer to the 4 bytes
//              int little                              1 for little-endian, 0 for big-endian
// Return:      uint32_t                                 value
//-------------------------------------------------------------------------------------------------
static uint32_t get32(const unsigned char *p, int little)
{
    if (little) return ((uint32_t)p[3] << 24) | ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | p[0];
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

//-------------------------------------------------------------------------------------------------
// Function:    get16
// Description: Read a 16-bit value in the given byte order.
// Parameter:   const unsigned char *p                  pointer to the 2 bytes
//              int little                              1 for little-endian, 0 for big-endian
// Return:      unsigned int                            value
//-------------------------------------------------------------------------------------------------
static unsigned int get16(const unsigned char *p, int little)
{
    return little ? (unsigned int)(p[1] << 8) | p[0] : (unsigned int)(p[0] << 8) | p[1];
}

#include "ident_arm64.h"
#else
//-------------------------------------------------------------------------------------------------
// Function:    count_rof_signatures
// Description: Count the ROF sync words $DEADFACE in the whole file; more than one hints
//              at a library of concatenated ROFs. Rewinds the file before and after.
// Parameter:   FILE *input                             open file
// Return:      int                                     number of signatures found
//-------------------------------------------------------------------------------------------------
static int count_rof_signatures(FILE *input)
{
    int a, b, c, d, count = 0;
    rewind(input);
    a = fgetc(input); b = fgetc(input); c = fgetc(input); d = fgetc(input);
    while (d != EOF) {
        if (a == 0xde && b == 0xad && c == 0xfa && d == 0xce) ++count;
        a = b; b = c; c = d; d = fgetc(input);
    }
    rewind(input);
    return count;
}

//-------------------------------------------------------------------------------------------------
// Function:    identify_other
// Description: Recognize ELF, ROF and LIB-GEN files by their signature before the data
//              is interpreted as a Q9 module header.
// Parameter:   FILE *input                             open file, positioned at the start
//              const char *path                        file name for the messages
//              int quiet                               1 for the concise -q output
// Return:      int                                     0 recognized, 1 error, -1 other format
//-------------------------------------------------------------------------------------------------
static int identify_other(FILE *input, const char *path, int quiet)
{
    unsigned char b[64];
    size_t n;
    n = fread((char *)b, 1, sizeof b, input);
    if (n >= 4 && b[0] == 0x7f && b[1] == 'E' && b[2] == 'L' && b[3] == 'F') {
        if (n < 16) { fprintf(stderr, "incomplete ELF header in file \"%s\"\015", path); return 1; }
        if (quiet) printf("%s ELF%u %s-endian\015", path, b[4] == 2 ? 64 : 32, b[5] == 1 ? "little" : "big");
        else printf("Format: ELF%u, %s-endian, class %u, data encoding %u\015", b[4] == 2 ? 64 : 32, b[5] == 1 ? "little" : "big", b[4], b[5]);
        return 0;
    }
    if (n >= 4 && b[0] == 0xde && b[1] == 0xad && b[2] == 0xfa && b[3] == 0xce) {
        int count = count_rof_signatures(input);
        if (quiet) printf("%s %s\015", path, count > 1 ? "ROF-LIB?" : "ROF");
        else if (count > 1) printf("Format: possible concatenated ROF library (%d ROF signatures; heuristic)\015", count);
        else printf("Format: Q9 ROF relocatable object\015");
        return 0;
    }
    if (n >= 4 && b[0] == 0x2d && b[1] == 0x00 && b[2] == 0xd5 && b[3] == 0xbc) {
        if (quiet) printf("%s LIB-GEN\015", path);
        else printf("Format: LIB-GEN library archive (signature 2D00D5BC); detailed index decoding not implemented\015");
        return 0;
    }
    return -1;
}

static int ident_file_read(void *ctx, uint32_t offset, void *buffer, unsigned int count)
{
    FILE *input = ctx;
    return fseek(input, (long)offset, SEEK_SET) || fread(buffer, 1, count, input) != count;
}

static int identify(const char *path, int quiet)
{
    struct q9_ident_info m;
    FILE *input = fopen(path, "rb");
    long extent;
    int result;
    if (!input) { fprintf(stderr, "unable to open file \"%s\"\015", path); return 1; }
    result = identify_other(input, path, quiet);
    if (result >= 0) { fclose(input); return result; }
    // ftell() returns a long; a file whose size does not fit into 32 bits is refused.
    if (fseek(input, 0, SEEK_END) || (extent = ftell(input)) < 0 || (unsigned long)extent != (uint32_t)extent) { fclose(input); return 1; }
    result = q9_ident_parse(ident_file_read, input, (uint32_t)extent, &m);
    fclose(input);
    if (result) { fprintf(stderr, "ident: invalid, unsupported or truncated module '%s'\015", path); return 1; }
    if (quiet) printf("%s %08x %04x $%06x %c %s\015", m.name, (unsigned int)m.size, m.type_lang, (unsigned int)m.crc,
                      m.good_crc && m.good_parity ? '.' : '?', m.format);
    else {
        printf("Format: %s\015Header for: %s\015", m.format, m.name);
        printf("Module size: $%08x  Edition: %u\015", (unsigned int)m.size, m.edition);
        printf("Type: %s  Language: %u  Access: $%04x\015", type_name(m.type_lang >> 8), m.type_lang & 255, m.access);
        printf("Module CRC: $%06x %s CRC\015Header parity: %s parity\015", (unsigned int)m.crc,
               m.good_crc ? "Good" : "Bad", m.good_parity ? "Good" : "Bad");
        if (m.exec) printf("Execution offset: $%08x  Data size: $%08x  Stack: $%08x\015", (unsigned int)m.exec, (unsigned int)m.data, (unsigned int)m.stack);
    }
    return m.good_crc && m.good_parity ? 0 : 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    identify_list
// Description: Identify every file named in a list, one path per line.
// Parameter:   FILE *input                             list of path names (-z)
//              int quiet                               1 for the concise -q output
// Return:      int                                     0 on success, 1 if any file failed
//-------------------------------------------------------------------------------------------------
static int identify_list(FILE *input, int quiet)
{
    char line[256];
    int status;
    status = 0;
    while (fgets(line, sizeof line, input) != NULL) {
        char *end = line + strlen(line);
        while (end > line && (end[-1] == '\015' || end[-1] == '\012')) --end;
        *end = 0;
        if (*line != 0 && identify(line, quiet) != 0) status = 1;
    }
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and identify every named file and the files of a -z list.
// Parameter:   int argc                                count of command line parameters
//              char **argv                             command line parameters
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    FILE *list;
    int quiet, status, names;
    list = NULL; quiet = 0; status = 0; names = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) { usage(); return 0; }
        else if (strcmp(*argv, "-q") == 0) quiet = 1;
        else if (strcmp(*argv, "-z") == 0) list = stdin;
        else if (strncmp(*argv, "-z=", 3) == 0) {
            list = fopen(*argv + 3, "r");
            if (list == NULL) { fprintf(stderr, "unable to open '%s'\015", *argv + 3); return 1; }
        } else if (**argv == '-') { fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1; }
        else { ++names; if (identify(*argv, quiet) != 0) status = 1; }
    }
    if (list != NULL) status |= identify_list(list, quiet);
    if (list == NULL && names == 0) { fputs("missing module paths or -z list\015", stderr); status = 1; }
    if (list != NULL && list != stdin) fclose(list);
    return status;
}

#endif /* __Q9_ARM64__ */
