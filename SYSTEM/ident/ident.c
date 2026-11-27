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
#include "../../include/q9_module_file.h"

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
    fputs("     -z=<file> read module paths from <file>\015", stdout);
    fputs("     -z        read module paths from standard input\015", stdout);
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

//-------------------------------------------------------------------------------------------------
// Function:    language_compact_word
// Description: Return the name of an 8-bit compact module language (lower nibble of type/lang).
// Parameter:   unsigned int language                   language code 0..15
// Return:      const char *                            language name
//-------------------------------------------------------------------------------------------------
static const char *language_compact_word(unsigned int language)
{
    switch (language) {
    case 0: return "data";
    case 1: return "8-bit object code";
    case 2: return "BASIC I-code";
    case 3: return "PASCAL P-code";
    case 4: return "COBOL I-code";
    default: return "reserved";
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    identify_compact_module
// Description: Recognize and print a compact 8-bit module. Its header is the 9-byte
//              common header with sync word $87CD (not the $4AFC header of Q9/68k and Q9/x86);
//              the header check byte is the inverted XOR of the first 8 bytes and the
//              module name ends with a high-bit-set character.
// Parameter:   FILE *input                             open file
//              const char *path                        file name for the messages
//              int quiet                               1 for the concise -q output
// Return:      int                                     0 recognized, 1 error, -1 other format
//-------------------------------------------------------------------------------------------------
static int identify_compact_module(FILE *input, const char *path, int quiet)
{
    unsigned char h[9], check;
    unsigned int size, name_offset, type, lang, attrrev;
    char name[64];
    int i, value;

    rewind(input);
    if (fread((char *)h, 1, 2, input) != 2 || h[0] != 0x87 || h[1] != 0xcd) {
        rewind(input);
        return -1;
    }
    if (fread((char *)h + 2, 1, 7, input) != 7) {
        fprintf(stderr, "incomplete compact module header in file \"%s\"\015", path);
        return 1;
    }
    check = 0;
    for (i = 0; i < 8; ++i) check ^= h[i];
    if ((unsigned char)~check != h[8]) {
        fprintf(stderr, "compact module header check wrong in file \"%s\"\015", path);
        return 1;
    }
    size = get16(h + 2, 0);
    name_offset = get16(h + 4, 0);
    type = h[6] >> 4;
    lang = h[6] & 0x0f;
    attrrev = h[7];
    if (size < 12 || name_offset < 9 || name_offset >= size - 3 ||
        fseek(input, (long)name_offset, 0) != 0) {
        fprintf(stderr, "invalid compact module header in file \"%s\"\015", path);
        return 1;
    }
    for (i = 0; i < (int)sizeof name - 1; ++i) {
        value = fgetc(input);
        if (value == EOF || name_offset + i >= size - 3) {
            fprintf(stderr, "can't read compact module name in \"%s\"\015", path);
            return 1;
        }
        name[i] = (char)(value & 0x7f);
        if (value & 0x80) break;
    }
    if (i >= (int)sizeof name - 1) {
        fprintf(stderr, "compact module name too long in \"%s\"\015", path);
        return 1;
    }
    name[i + 1] = 0;
    if (quiet) {
        printf("%s %04x %02x Q9-8BIT\015", name, size, h[6]);
    } else {
        printf("Format: 8-bit compact module (sync $87CD; 9-byte common header)\015");
        printf("Header for: %s\015", name);
        printf("Module size: $%04x  Name offset: $%04x\015", size, name_offset);
        printf("Type: %s (%u)  Language: %s (%u)\015", type_name(type), type,
               language_compact_word(lang), lang);
        printf("Attributes/Revision: $%02x  Header check: valid\015", attrrev);
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    identify
// Description: Identify one file: try the other formats and the 8-bit compact header first, then
//              decode the Q9/68k (big-endian) or Q9/x86 (little-endian) module header.
// Parameter:   const char *path                        file name
//              int quiet                               1 for the concise -q output
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int identify(const char *path, int quiet)
{
    FILE *input;
    unsigned char raw[88];
    char name[64];
    unsigned long module_size, name_offset, exec = 0, data = 0, stack = 0;
    unsigned int type_lang, access, edition, type;
    int little, value, length = 0, executable;
    size_t n;
    input = fopen(path, "rb");
    if (!input) { fprintf(stderr, "unable to open file \"%s\"\015", path); return 1; }
    {
        int other = identify_other(input, path, quiet);
        if (other >= 0) { fclose(input); return other; }
    }
    {
        int legacy = identify_compact_module(input, path, quiet);
        if (legacy >= 0) { fclose(input); return legacy; }
    }
    rewind(input);
    n = fread((char *)raw, 1, sizeof raw, input);
    if (n < 24) { fclose(input); fputs("truncated module header\015", stderr); return 1; }
    little = q9_mbyteorder(raw);
    if (little < 0) { fclose(input); fputs("invalid module sync bytes\015", stderr); return 1; }
    module_size = q9_mget32(raw + 4, little);
    name_offset = q9_mget32(raw + 12, little);
    type_lang = q9_mget16(raw + 18, little);
    access = q9_mget16(raw + 16, little);
    edition = q9_mget16(raw + 22, little);
    type = (type_lang >> 8) & 255;
    executable = type == 1 || type == 2;
    if (module_size < (unsigned long)(little ? 91 : 51) || name_offset >= module_size - 3 ||
        n < (size_t)(little ? 88 : (executable ? 64 : 48))) {
        fclose(input); fputs("incomplete or invalid module header\015", stderr); return 1;
    }
    if (executable) {
        exec = q9_mget32(raw + (little ? 36 : 48), little);
        data = q9_mget32(raw + (little ? 44 : 56), little);
        stack = q9_mget32(raw + (little ? 48 : 60), little);
    }
    if (fseek(input, name_offset, SEEK_SET)) { fclose(input); return 1; }
    for (;;) {
        if (name_offset + (unsigned long)length >= module_size - 3) { fclose(input); return 1; }
        value = fgetc(input);
        if (value == EOF || length >= (int)sizeof name - 1) { fclose(input); return 1; }
        if (!value) break;
        name[length++] = (char)value;
    }
    name[length] = 0;
    if (quiet) printf("%s %08lx %04x %s\015", name, module_size, type_lang, little ? "Q9-x86-LE" : "Q9-68k-BE");
    else {
        printf("Format: %s\015", little ? "Q9/x86 little-endian module" : "Q9/68k big-endian module");
        printf("Header for: %s\015", name);
        printf("Module size: $%08lx  Edition: %u\015", module_size, edition);
        printf("Type: %s  Language: %u  Access: $%04x\015", type_name(type), type_lang & 255, access);
        if (executable) printf("Execution offset: $%08lx  Data size: $%08lx  Stack: $%08lx\015", exec, data, stack);
    }
    fclose(input);
    return 0;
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
