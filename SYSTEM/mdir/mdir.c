//-------------------------------------------------------------------------------------------------
// File:        mdir.c
//
// Description: Display the Q9 module directory.
// Owner:       afoe / cla
// Version:     0.15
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
// 26-11-30| 0.13| ARM64 snapshot adapter and native-width display                          | cod
// 26-12-06| 0.14| 68k: module headers and names with Q$CpyMem, sizes from the header,       | cla
//         |     | -e/-a/-u/-t=/name filters as on ARM64                                    |
// 26-12-06| 0.15| Module names end at NUL or at a high-bit character (review)              | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include "../../include/q9_error.h"
#include <string.h>
#include <time.h>
#include <module.h>
#if defined(__Q9_XTENSA__) || defined(__Q9_X86__)
#define MD_ADDR_COLUMN "-8"
#define MD_ADDR_GAP "         "
#define MD_ADDR_RULE "--------"
#else
#define MD_ADDR_COLUMN "-16"
#define MD_ADDR_GAP " "
#define MD_ADDR_RULE "----------------"
#endif
#if !defined(__Q9_ARM64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
#include <stdint.h>
#endif

// Command line options: -u, -a, -e (1 = set), the type of -t= (-1 = all types) and the
// module names to show (none = all).
struct options {
    int unformatted, language, extended, type;
    int name_count;
    const char *names[16];
};

#if !defined(__Q9_ARM64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
#define DIR_ENTRIES     256     // module directory entries copied with Q$GModDr
#define MAX_NAMES       16      // module names accepted on the command line
#define NAME_SIZE       32      // buffer for a module name read from its header (with NUL)
#define NAME_END_BIT    0x80    // high bit set: last character of a module name
#define NAME_CHAR_MASK  0x7f    // character bits of a module name byte
#define TYPE_COUNT      16      // number of module type codes (4 bits)
#define SYSTEM_MEMORY   0       // owner process ID 0 makes Q$CpyMem read system memory
#define NAME_WIDTH      12      // width of a name column in the short listing
#define NAME_COLUMNS    5       // names per line in the short listing
#define TYPE_SHIFT      8       // module type in the high byte of the type/language word
#define LOW_BYTE        0xFF    // language in the low byte of the type/language word
#define GROUP_SHIFT     16      // group number in the high word of the owner
#define LOW_WORD        0xFFFF  // user number in the low word of the owner

// Q$CpyMem: copy memory owned by another process (here: the system) into a buffer of this
// process. Q9/68k uses the wrapper in mdir_cpymem.a, Q9/x86 the library binding.
#ifdef __Q9_X86__
extern error_code q9_x86_copy_memory(u_int32 owner_pid, u_int32 count, void *src, void *dst);
#define _mdir_cpymem q9_x86_copy_memory
#else
extern error_code _mdir_cpymem(u_int16 owner_pid, u_int32 count, void *src, void *dst);
#endif

// One module as it is listed: directory entry plus the fields of its header.
struct module_line {
    uint32_t address;           // address of the module header
    uint32_t size;              // module size from the header
    uint32_t owner;             // group (high word) and user (low word)
    uint16_t access;            // access permissions
    uint16_t type;              // module type 0..15
    uint16_t language;          // module language
    uint16_t attrrev;           // attributes (high byte) and revision (low byte)
    uint16_t edition;           // edition number
    uint16_t link;              // link count from the module directory
    char name[NAME_SIZE];       // module name
};

// The module directory is copied into this buffer.
static struct mod_dir directory_buffer[DIR_ENTRIES];
#endif

//-------------------------------------------------------------------------------------------------
// Function:    type_word
// Description: Return the short name of a module type code.
// Parameter:   unsigned int type                       module type code 0..15
// Return:      const char *                            type name, "????" if unknown
//-------------------------------------------------------------------------------------------------
static const char *type_word(unsigned int type)
{
    switch (type) {
    case 1: return "Prog";
    case 2: return "Subr";
    case 4: return "Data";
    case 11: return "Trap";
    case 12: return "Sys";
    case 13: return "Fman";
    case 14: return "Driv";
    case 15: return "Desc";
    default: return "????";
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    language_word
// Description: Return the short name of a module language code.
// Parameter:   unsigned int language                   module language code
// Return:      const char *                            language name, empty if unknown
//-------------------------------------------------------------------------------------------------
static const char *language_word(unsigned int language)
{
    switch (language) {
    case 1: return "Obj";
    case 2: return "Bas";
    case 3: return "Pasc";
    case 4: return "C";
    case 5: return "Cobl";
    case 6: return "Fort";
    default: return "";
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   mdir [<opts>] [<mod names>] [<opts>]\015Purpose: list entries of the resident module directory\015", stdout);
#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
    fputs("     -u        unformatted module names, one per line\015     -a        show language instead of type in an extended listing\015     -e        show address, size, owner, permissions and revisions\015     -t=<type> filter entries by module type <type>\015", stdout);
#else
    fputs("     -u        unformatted module names, one per line\015", stdout);
    fputs("     -a        show language instead of type in an extended listing\015", stdout);
    fputs("     -e        show address, size, owner, permissions and revisions\015", stdout);
    fputs("     -t=<type> filter entries by module type <type>\015", stdout);
#endif
}

//-------------------------------------------------------------------------------------------------
// Function:    same_name
// Description: Compare two module names without regard to case.
// Parameter:   const char *a                           first name
//              const char *b                           second name
// Return:      int                                     1 if equal, else 0
//-------------------------------------------------------------------------------------------------
static int same_name(const char *a, const char *b)
{
    while (*a && *b) {
        int x = *a++, y = *b++;
        if (x >= 'A' && x <= 'Z') x += 'a' - 'A';
        if (y >= 'A' && y <= 'Z') y += 'a' - 'A';
        if (x != y) return 0;
    }
    return *a == *b;
}

#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
static int selected(const struct mod_dir *entry, const struct options *options)
{
    int i;
    if (!entry->md_mptr || (options->type >= 0 && entry->md_type != options->type)) return 0;
    if (!options->name_count) return 1;
    for (i = 0; i < options->name_count; i++) if (same_name(entry->md_name, options->names[i])) return 1;
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_module
// Description: Print one module directory entry in the selected format; empty entries
//              are skipped.
// Parameter:   struct mod_dir *entry                   module directory entry
//              struct options *options                 command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_module(struct mod_dir *entry, struct options *options)
{
    if (entry->md_mptr == NULL) return;
    char owner[12], reverse[6];
    unsigned int values[2], n, k, used = 0;
    if (!selected(entry, options)) return;
    if (options->unformatted) { printf("%s\015", entry->md_name); return; }
    values[0] = entry->md_owner >> 16; values[1] = entry->md_owner & 65535U;
    for (k = 0; k < 2; k++) {
        unsigned int value = values[k]; n = 0;
        do { reverse[n++] = (char)('0' + value % 10); value /= 10; } while (value);
        while (n) owner[used++] = reverse[--n];
        if (!k) owner[used++] = '.';
    }
    owner[used] = 0;
#if defined(__Q9_XTENSA__) || defined(__Q9_X86__)
    printf("%08lx" MD_ADDR_GAP "%8lu %11s %04x %-4s %04x %5u %4ld %s\015",
#else
    printf("%016lx" MD_ADDR_GAP "%8lu %11s %04x %-4s %04x %5u %4ld %s\015",
#endif
           (unsigned long)entry->md_mptr, (unsigned long)entry->md_size, owner,
           entry->md_access, options->language ? language_word(entry->md_language) : type_word(entry->md_type),
           entry->md_attrrev, entry->md_edition, (long)entry->md_link, entry->md_name);
}
#endif

#if !defined(__Q9_ARM64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
//-------------------------------------------------------------------------------------------------
// Function:    terminate_name
// Description: Terminate a module name copied from memory. The name ends with a NUL byte or with
//              a character that has the high bit set (its low 7 bits are the last character),
//              whichever comes first; without either the name is cut after length bytes.
// Parameter:   char *name                              copied name bytes, NUL is written here
//              u_int32 length                          number of copied bytes
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void terminate_name(char *name, u_int32 length)
{
    u_int32 index;
    unsigned char byte;

    for (index = 0; index < length; ++index) {
        byte = (unsigned char)name[index];
        if (byte == 0) return;
        if (byte & NAME_END_BIT) {
            name[index] = (char)(byte & NAME_CHAR_MASK);
            name[index + 1] = 0;
            return;
        }
    }
    name[length] = 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    read_module
// Description: Fill a listing line from a module directory entry: the header and the name of
//              the module are copied from system memory with Q$CpyMem. The name is read only up
//              to the end of the module and terminated by terminate_name().
// Parameter:   const struct mod_dir *entry             module directory entry
//              struct module_line *line                receives the fields
// Return:      int                                     1 on success, 0 for an empty entry or a
//                                                      header that can't be read
//-------------------------------------------------------------------------------------------------
static int read_module(const struct mod_dir *entry, struct module_line *line)
{
    mh_com header;
    u_int32 length;

    if (entry->md_mptr == NULL) return 0;
    if (_mdir_cpymem(SYSTEM_MEMORY, sizeof header, entry->md_mptr, &header) != 0) return 0;
    if (header._msync != MODSYNC || header._mname >= header._msize) return 0;
    line->address = (uint32_t)entry->md_mptr;
    line->size = header._msize;
    line->owner = header._mowner;
    line->access = header._maccess;
    line->type = (uint16_t)(header._mtylan >> TYPE_SHIFT);
    line->language = (uint16_t)(header._mtylan & LOW_BYTE);
    line->attrrev = header._mattrev;
    line->edition = header._medit;
    line->link = entry->md_link;
    length = header._msize - header._mname;
    if (length > NAME_SIZE - 1) length = NAME_SIZE - 1;
    if (_mdir_cpymem(SYSTEM_MEMORY, length, (char *)entry->md_mptr + header._mname, line->name) != 0)
        return 0;
    terminate_name(line->name, length);
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    selected_line
// Description: Check a module against the type of -t= and the module names of the command line.
// Parameter:   const struct module_line *line          module
//              const struct options *options           command line options
// Return:      int                                     1 if the module is shown, else 0
//-------------------------------------------------------------------------------------------------
static int selected_line(const struct module_line *line, const struct options *options)
{
    int index;

    if (options->type >= 0 && line->type != (uint16_t)options->type) return 0;
    if (options->name_count == 0) return 1;
    for (index = 0; index < options->name_count; ++index)
        if (same_name(line->name, options->names[index])) return 1;
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_line
// Description: Print one line of the extended listing (-e): address, size, owner, permissions,
//              type or language (-a), revisions, edition, link count and name.
// Parameter:   const struct module_line *line          module
//              const struct options *options           command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_line(const struct module_line *line, const struct options *options)
{
    printf("%08x %8u %5u.%-5u ", (unsigned int)line->address, (unsigned int)line->size,
           (unsigned int)(line->owner >> GROUP_SHIFT), (unsigned int)(line->owner & LOW_WORD));
    printf("%04x %-4s %04x ", (unsigned int)line->access,
           options->language ? language_word(line->language) : type_word(line->type),
           (unsigned int)line->attrrev);
    printf("%5u %5u %s\015", (unsigned int)line->edition, (unsigned int)line->link, line->name);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_banner
// Description: Print the title of the short listing or the column heads of the extended one;
//              the unformatted listing (-u) has neither.
// Parameter:   const struct options *options           command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_banner(const struct options *options)
{
    time_t now;
    struct tm *current;

    if (options->unformatted) return;
    if (options->extended) {
        printf("  Addr     Size      Owner    Perm %s Revs  Ed #  Lnk  Module name\015",
               options->language ? "Lang" : "Type");
        fputs("-------- -------- ----------- ---- ---- ---- ----- ----- --------------\015", stdout);
        return;
    }
    now = time((time_t *)0);
    current = localtime(&now);
    if (current != NULL)
        printf("   Module Directory at %02d:%02d:%02d\015", current->tm_hour, current->tm_min, current->tm_sec);
    else
        fputs("   Module Directory\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    parse_options
// Description: Read the options and module names of the command line; options may be combined
//              (-ea) and stand before or after the names.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
//              struct options *options                 receives the options
// Return:      int                                     -1 to go on, else the exit status
//                                                      (0 after -?, 1 on an error)
//-------------------------------------------------------------------------------------------------
static int parse_options(int argc, char **argv, struct options *options)
{
    int arg;
    unsigned int index;
    const char *text;

    memset(options, 0, sizeof *options);
    options->type = -1;
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (strncmp(text, "-t=", 3) == 0) {
            options->type = -1;
            for (index = 0; index < TYPE_COUNT; ++index)
                if (same_name(text + 3, type_word(index))) options->type = (int)index;
            if (options->type < 0) {
                fprintf(stderr, "mdir: unrecognized module type '%s'\015", text + 3);
                return 1;
            }
        } else if (*text == '-') {
            while (*++text) {
                if (*text == '?') { usage(); return 0; }
                if (*text == 'e') options->extended = 1;
                else if (*text == 'a') options->language = 1;
                else if (*text == 'u') options->unformatted = 1;
                else { fprintf(stderr, "mdir: unrecognized option '%c'\015", *text); return 1; }
            }
        } else {
            if (options->name_count == MAX_NAMES) { fputs("mdir: too many module names\015", stderr); return 1; }
            options->names[options->name_count++] = text;
        }
    }
    return -1;
}
#endif

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Read the module directory with _os_get_moddir and print its entries.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------

#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
/* Reference display: names by default; -e shows header metadata, name last. */
static int arm64_main(int argc, char **argv)
{
    struct options options;
    unsigned int count, i, column = 0, width = 1, columns;
    time_t now; struct tm *current;
    memset(&options, 0, sizeof options); options.type = -1;
    for (int arg = 1; arg < argc; arg++) {
        const char *text = argv[arg];
        if (strncmp(text, "-t=", 3) == 0) {
            options.type = -1;
            for (i = 0; i < 16; i++) if (same_name(text + 3, type_word(i))) options.type = (int)i;
            if (options.type < 0) { fprintf(stderr, "unrecognized module type \"%s\"\015", text + 3); return 1; }
        } else if (*text == '-') {
            while (*++text) {
                if (*text == '?') { usage(); return 0; }
                if (*text == 'e') options.extended = 1;
                else if (*text == 'a') options.language = 1;
                else if (*text == 'u') options.unformatted = 1;
                else { fprintf(stderr, "unrecognized option '%c'\015", *text); return 1; }
            }
        } else {
            if (options.name_count == 16) { fputs("too many module names\015", stderr); return 1; }
            options.names[options.name_count++] = text;
        }
    }
    struct mod_dir entry;
    for(count=0;!q9_module_entry(count,&entry);count++) {
        if(selected(&entry,&options)) {
            unsigned int length=(unsigned int)strlen(entry.md_name);
            if(length>width) width=length;
        }
    }
    if (!options.unformatted && !options.extended) {
        now = time((time_t *)0); current = localtime(&now);
        if (current) printf("Module Directory at %02d:%02d:%02d\015", current->tm_hour, current->tm_min, current->tm_sec);
        else fputs("Module Directory\015", stdout); /* no fabricated wall clock */
    }
    if (options.extended && !options.unformatted) {
        printf("%" MD_ADDR_COLUMN "s" MD_ADDR_GAP " %8s %11s %4s %-4s %4s %5s %4s %s\015", "Addr", "Size", "Owner", "Perm", options.language ? "Lang" : "Type", "Revs", "Ed #", "Lnk", "Module name");
        printf("%s" MD_ADDR_GAP " %8s %11s %4s %-4s %4s %5s %4s %s\015", MD_ADDR_RULE, "--------", "-----------", "----", "----", "----", "-----", "----", "-----------");
    }
    width += 2; columns = 80 / width;
    if (!columns) columns = 1;
    for (i = 0; i < count; i++) {
        if(q9_module_entry(i,&entry)) break;
        if (!selected(&entry, &options)) continue;
        if (options.extended || options.unformatted) print_module(&entry, &options);
        else {
            unsigned int length = (unsigned int)strlen(entry.md_name);
            fputs(entry.md_name, stdout);
            if (++column == columns) { putchar('\015'); column = 0; }
            else while (length++ < width) putchar(' ');
        }
    }
    if (column) putchar('\015');
    return 0;
}
#endif

int main(int argc, char **argv)
{
#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
    return arm64_main(argc, argv);
#else
    struct options options;
    struct module_line line;
    u_int32 directory_size;
    error_code error;
    unsigned int count, item, column;
    int status;

    status = parse_options(argc, argv, &options);
    if (status >= 0) return status;
    directory_size = sizeof directory_buffer;
    error = _os_get_moddir(directory_buffer, &directory_size);
    if (error != 0) {
        fprintf(stderr, "mdir: can't get module directory - Error #" Q9_ERROR_FORMAT "\015", Q9_ERROR_ARGS(error));
        return 1;
    }
    count = directory_size / sizeof(struct mod_dir);
    if (count > DIR_ENTRIES) count = DIR_ENTRIES;
    print_banner(&options);
    column = 0;
    for (item = 0; item < count; ++item) {
        if (!read_module(&directory_buffer[item], &line) || !selected_line(&line, &options)) continue;
        if (options.unformatted) printf("%s\015", line.name);
        else if (options.extended) print_line(&line, &options);
        else {
            unsigned int length = (unsigned int)strlen(line.name);
            fputs(line.name, stdout);
            if (++column == NAME_COLUMNS) { putchar('\015'); column = 0; }
            else do putchar(' '); while (++length < NAME_WIDTH);
        }
    }
    if (column) putchar('\015');
    return 0;
#endif
}
