//-------------------------------------------------------------------------------------------------
// File:        mdir.c
//
// Description: Display the Q9 module directory.
// Owner:       afoe / cla
// Version:     0.13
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
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include "../../include/q9_error.h"
#include <string.h>
#include <time.h>
#include <module.h>
#if defined(__Q9_XTENSA__) || defined(__Q9_X86__)
#define MD_ADDR_DIGITS "08"
#define MD_ADDR_COLUMN "-8"
#define MD_ADDR_RULE "--------"
#else
#define MD_ADDR_DIGITS "016"
#define MD_ADDR_COLUMN "-16"
#define MD_ADDR_RULE "----------------"
#endif

// Command line options: -u, -a, -e (1 = set) and the type of -t= (-1 = all types).
struct options {
    int unformatted, language, extended, type;
#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
    int name_count;
    const char *names[16];
#endif
};
#if !defined(__Q9_ARM64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
// Legacy ports copy the module directory into this buffer.
static struct mod_dir directory_buffer[256];
#endif

//-------------------------------------------------------------------------------------------------
// Function:    type_word
// Description: Return the short name of a module type code.
// Parameter:   unsigned int type                       module type code 0..15
// Return:      const char *                            type name, "????" if unknown
//-------------------------------------------------------------------------------------------------
static const char *type_word(unsigned int type)
{
#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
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
#else
    switch (type) {
    case 0: return "bas";
    case 1: return "obj";
    case 2: return "sys";
    case 3: return "mult";
    case 4: return "data";
    case 5: return "cdata";
    case 6: return "trap";
    case 7: return "data";
    case 8: return "data";
    case 9: return "subr";
    case 10: return "prog";
    case 11: return "trap";
    case 12: return "data";
    case 13: return "fman";
    case 14: return "driv";
    case 15: return "desc";
    default: return "????";
    }
#endif
}

//-------------------------------------------------------------------------------------------------
// Function:    language_word
// Description: Return the short name of a module language code.
// Parameter:   unsigned int language                   module language code
// Return:      const char *                            language name, "????" if unknown
//-------------------------------------------------------------------------------------------------
static const char *language_word(unsigned int language)
{
#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
    switch (language) {
    case 1: return "Obj";
    case 2: return "Bas";
    case 3: return "Pasc";
    case 4: return "C";
    case 5: return "Cobl";
    case 6: return "Fort";
    default: return "";
    }
#else
    switch (language) {
    case 0: return "bas";
    case 1: return "obj";
    case 2: return "sys";
    case 3: return "cobl";
    case 4: return "cobl";
    case 5: return "cobl";
    case 6: return "fort";
    case 7: return "pasc";
    default: return "????";
    }
#endif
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
    fputs("     -u        plain single-column address output\015     -a        show module language in place of type\015     -e        detailed listing with group and check fields\015     -t=<type> filter entries by module type <type>\015", stdout);
#endif
}

//-------------------------------------------------------------------------------------------------
// Function:    print_module
// Description: Print one module directory entry in the selected format; empty entries
//              are skipped.
// Parameter:   struct mod_dir *entry                   module directory entry
//              struct options *options                 command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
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
static int selected(const struct mod_dir *entry, const struct options *options)
{
    int i;
    if (!entry->md_mptr || (options->type >= 0 && entry->md_type != options->type)) return 0;
    if (!options->name_count) return 1;
    for (i = 0; i < options->name_count; i++) if (same_name(entry->md_name, options->names[i])) return 1;
    return 0;
}
#endif

static void print_module(struct mod_dir *entry, struct options *options)
{
    if (entry->md_mptr == NULL) return;
#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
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
    printf("%" MD_ADDR_DIGITS "lx %8lu %11s %04x %-4s %04x %5u %4d %s\015",
           (unsigned long)entry->md_mptr, (unsigned long)entry->md_size, owner,
           entry->md_access, options->language ? language_word(entry->md_language) : type_word(entry->md_type),
           entry->md_attrrev, entry->md_edition, (int)entry->md_link, entry->md_name);
#else

    if (options->unformatted) { printf("$%08lx\015", (unsigned long)entry->md_mptr); return; }
    if (options->extended)
        printf("%08lx %8ld %08lx %04x %04x %5u\015", (unsigned long)entry->md_mptr, (long)entry->md_static, (unsigned long)entry->md_group, entry->md_mchk, entry->md_link, entry->md_link);
    else
        printf("%08lx %8ld %5u\015", (unsigned long)entry->md_mptr, (long)entry->md_static, entry->md_link);
#endif
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Read the module directory with _os_get_moddir and print its entries.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------

#if defined(__Q9_ARM64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
/* OS-9 display: names by default; -e shows header metadata, name last. */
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
        printf("%" MD_ADDR_COLUMN "s %8s %11s %4s %-4s %4s %5s %4s %s\015", "Addr", "Size", "Owner", "Perm", options.language ? "Lang" : "Type", "Revs", "Ed #", "Lnk", "Module name");
        printf("%" MD_ADDR_COLUMN "s %8s %11s %4s %-4s %4s %5s %4s %s\015", MD_ADDR_RULE, "--------", "-----------", "----", "----", "----", "-----", "----", "-----------");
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
    u_int32 directory_size;
    error_code error;
    time_t now;
    struct tm *current;
    int index;
    options.unformatted = 0; options.language = 0; options.extended = 0; options.type = -1;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) { usage(); return 0; }
        if (strcmp(*argv, "-u") == 0) options.unformatted = 1;
        else if (strcmp(*argv, "-a") == 0) options.language = 1;
        else if (strcmp(*argv, "-e") == 0) options.extended = 1;
        else if (strncmp(*argv, "-t=", 3) == 0) {
            options.type = -1;
            for (index = 0; index < 16; ++index) if (strcmp(*argv + 3, type_word(index)) == 0) options.type = index;
            if (options.type < 0) { fprintf(stderr, "unrecognized module type \"%s\"\015", *argv + 3); return 1; }
        } else if (**argv == '-') { fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1; }
        else { fputs("module name filtering requires a kernel memory-copy service.\015", stderr); return 1; }
    }
    if (options.type >= 0) { fputs("module type filtering requires readable module headers.\015", stderr); return 1; }
    directory_size = sizeof directory_buffer;
    error = _os_get_moddir(directory_buffer, &directory_size);
    if (error != 0) { fprintf(stderr, "can't get module directory (error " Q9_ERROR_FORMAT ").\015", Q9_ERROR_ARGS(error)); return 1; }
    now = time((time_t *)0); current = localtime(&now);
    if (!options.unformatted && current != NULL) printf("Resident Modules at %02d:%02d:%02d\015", current->tm_hour, current->tm_min, current->tm_sec);
    if (options.extended && !options.unformatted) fputs("  Addr     Static   Group      Check Link\015-------- -------- ---------- ---- -----\015", stdout);
    { unsigned int count = directory_size / sizeof(struct mod_dir); unsigned int item; if (count > 256) count = 256; for (item = 0; item < count; ++item) print_module(&directory_buffer[item], &options); }
    return 0;

#endif
}
