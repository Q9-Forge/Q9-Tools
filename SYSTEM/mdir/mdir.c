//-------------------------------------------------------------------------------------------------
// File:        mdir.c
//
// Description: Display the Q9 module directory.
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
#include <time.h>
#include <module.h>

// Command line options: -u, -a, -e (1 = set) and the type of -t= (-1 = all types).
struct options { int unformatted; int language; int extended; int type; };
// copy of the module directory, filled by _os_get_moddir (at most 256 entries)
static struct mod_dir directory_buffer[256];

//-------------------------------------------------------------------------------------------------
// Function:    type_word
// Description: Return the short name of a module type code.
// Parameter:   unsigned int type                       module type code 0..15
// Return:      const char *                            type name, "????" if unknown
//-------------------------------------------------------------------------------------------------
static const char *type_word(unsigned int type)
{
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
}

//-------------------------------------------------------------------------------------------------
// Function:    language_word
// Description: Return the short name of a module language code.
// Parameter:   unsigned int language                   module language code
// Return:      const char *                            language name, "????" if unknown
//-------------------------------------------------------------------------------------------------
static const char *language_word(unsigned int language)
{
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
    fputs("     -u        plain single-column address output\015     -a        show module language in place of type\015     -e        detailed listing with group and check fields\015     -t=<type> filter entries by module type <type>\015", stdout);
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
    if (options->unformatted) { printf("$%08lx\015", (unsigned long)entry->md_mptr); return; }
    if (options->extended)
        printf("%08lx %8ld %08lx %04x %04x %5u\015", (unsigned long)entry->md_mptr, (long)entry->md_static, (unsigned long)entry->md_group, entry->md_mchk, entry->md_link, entry->md_link);
    else
        printf("%08lx %8ld %5u\015", (unsigned long)entry->md_mptr, (long)entry->md_static, entry->md_link);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Read the module directory with _os_get_moddir and print its entries.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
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
    if (error != 0) { fprintf(stderr, "can't get module directory (error %u).\015", (unsigned int)error); return 1; }
    now = time((time_t *)0); current = localtime(&now);
    if (!options.unformatted && current != NULL) printf("Resident Modules at %02d:%02d:%02d\015", current->tm_hour, current->tm_min, current->tm_sec);
    if (options.extended && !options.unformatted) fputs("  Addr     Static   Group      Check Link\015-------- -------- ---------- ---- -----\015", stdout);
    { unsigned int count = directory_size / sizeof(struct mod_dir); unsigned int item; if (count > 256) count = 256; for (item = 0; item < count; ++item) print_module(&directory_buffer[item], &options); }
    return 0;
}
