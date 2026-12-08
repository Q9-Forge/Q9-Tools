//-------------------------------------------------------------------------------------------------
// File:        ident.c
//
// Description: Display the header information of Q9 modules (Q9/68k, Q9/x86 and 8-bit compact)
//              and recognize ELF, ROF and LIB-GEN files.
// Owner:       afoe / cla
// Version:     0.12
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
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#if !defined(__Q9_ARM64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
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
#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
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

#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
//-------------------------------------------------------------------------------------------------
// Function:    get32
// Description: Read a 32-bit value in the given byte order.
// Parameter:   const unsigned char *p                  pointer to the 4 bytes
//              int little                              1 for little-endian, 0 for big-endian
// Return:      unsigned long                           value
//-------------------------------------------------------------------------------------------------
static unsigned long get32(const unsigned char *p, int little)
{
    if (little) return ((unsigned long)p[3] << 24) | ((unsigned long)p[2] << 16) | ((unsigned long)p[1] << 8) | p[0];
    return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) | ((unsigned long)p[2] << 8) | p[3];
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

static int ident_file_read(void *ctx, unsigned long offset, void *buffer, unsigned int count)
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
    if (fseek(input, 0, SEEK_END) || (extent = ftell(input)) < 0) { fclose(input); return 1; }
    result = q9_ident_parse(ident_file_read, input, (unsigned long)extent, &m);
    fclose(input);
    if (result) { fprintf(stderr, "ident: invalid, unsupported or truncated module '%s'\015", path); return 1; }
    if (quiet) printf("%s %08lx %04x $%06lx %c %s\015", m.name, m.size, m.type_lang, m.crc,
                      m.good_crc && m.good_parity ? '.' : '?', m.format);
    else {
        printf("Format: %s\015Header for: %s\015", m.format, m.name);
        printf("Module size: $%08lx  Edition: %u\015", m.size, m.edition);
        printf("Type: %s  Language: %u  Access: $%04x\015", type_name(m.type_lang >> 8), m.type_lang & 255, m.access);
        printf("Module CRC: $%06lx %s CRC\015Header parity: %s parity\015", m.crc,
               m.good_crc ? "Good" : "Bad", m.good_parity ? "Good" : "Bad");
        if (m.exec) printf("Execution offset: $%08lx  Data size: $%08lx  Stack: $%08lx\015", m.exec, m.data, m.stack);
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
