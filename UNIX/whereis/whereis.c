//-------------------------------------------------------------------------------------------------
// File:        whereis.c
//
// Description: Locate the binary, source and manual page files of a command (UNIX whereis).
//              Binaries are searched in the directories of PATH, /dd/CMDS and the module
//              directory in memory; manual pages in MANPATH or /dd/SYS/MAN; sources in /dd/SRC.
// Owner:       afoe / ada
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-08| 0.10| Initial version                                                          | ada
// 26-12-30| 0.11| Module names from the report of the 64-bit systems                       | cla
//---------+-----+--------------------------------------------------------------------------+------

#ifndef __Q9_NATIVE64__
#define UNIX_PROCESSES
#endif
#include <UNIX/stat.h>
#include "../common/unix.h"
#ifdef __Q9_NATIVE64__
#include <module.h>
#endif

#define MAX_DIRS        32      // search directories per kind
#define DIR_ENTRIES     256     // module directory entries copied with Q$GModDr
#define KIND_BINARY     0
#define KIND_MANUAL     1
#define KIND_SOURCE     2
#define KINDS           3

// Search directories of one kind.
struct dirs {
    int count;
    const char *names[MAX_DIRS];
};

static struct dirs search[KINDS];
static int want[KINDS];                     // kinds selected with -b, -m, -s (all if none)
static struct mod_dir module_directory[DIR_ENTRIES];
static int module_count;
static char path_copy[512];                 // copy of PATH, split in place
static char man_copy[512];                  // copy of MANPATH, split in place

// Suffixes tried for manual pages and sources.
static const char *const manual_suffixes[] = { "", ".1", ".2", ".3", ".4", ".5", ".6", ".7",
                                                ".8", ".txt", 0 };
static const char *const source_suffixes[] = { "", ".c", ".a", ".h", ".s", ".cpp", 0 };

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    whereis [-bms] [-B dir... -f] [-M dir... -f] [-S dir... -f] name ..." U_NL,
          stdout);
    fputs("Purpose:  locate the binary, source and manual page files of commands" U_NL, stdout);
    fputs("     -b        search only for binaries" U_NL, stdout);
    fputs("     -m        search only for manual pages" U_NL, stdout);
    fputs("     -s        search only for sources" U_NL, stdout);
    fputs("     -B dir... binary directories (instead of PATH, /dd/CMDS), end with -f" U_NL,
          stdout);
    fputs("     -M dir... manual page directories (instead of MANPATH, /dd/SYS/MAN)" U_NL, stdout);
    fputs("     -S dir... source directories (instead of /dd/SRC)" U_NL, stdout);
    fputs("     -f        end of a directory list, the names follow" U_NL, stdout);
    fputs("A module in memory is reported as <name> (module)." U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    add_dir
// Description: Add a search directory of a kind (duplicates are skipped).
// Parameter:   int kind                                KIND_*
//              const char *name                        directory
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void add_dir(int kind, const char *name)
{
    struct dirs *list = &search[kind];
    int index;

    if (*name == 0 || list->count == MAX_DIRS) return;
    for (index = 0; index < list->count; ++index)
        if (strcmp(list->names[index], name) == 0) return;
    list->names[list->count++] = name;
}

//-------------------------------------------------------------------------------------------------
// Function:    add_list
// Description: Add the directories of a list separated by ':' or ' ' (PATH, MANPATH).
// Parameter:   int kind                                KIND_*
//              const char *value                       list, may be NULL
//              char *copy                              buffer for the split copy (512 bytes)
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void add_list(int kind, const char *value, char *copy)
{
    char *item;

    if (value == NULL) return;
    strncpy(copy, value, 511);
    copy[511] = 0;
    for (item = strtok(copy, ": "); item != NULL; item = strtok(NULL, ": ")) add_dir(kind, item);
}

//-------------------------------------------------------------------------------------------------
// Function:    exists
// Description: Check whether a path exists.
// Parameter:   const char *path                        path
// Return:      int                                     1 if it exists
//-------------------------------------------------------------------------------------------------
static int exists(const char *path)
{
    struct stat info;
    return stat(path, &info) == 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    in_memory
// Description: Check whether a module of that name is in the module directory.
// Parameter:   const char *name                        module name
// Return:      int                                     1 if found
//-------------------------------------------------------------------------------------------------
static int in_memory(const char *name)
{
    char found[U_NAME_MAX];
    struct mod_dir *entry;
    int index;

    for (index = 0; index < module_count; ++index) {
        entry = module_directory + index;
        if (entry->md_mptr == NULL) continue;
#ifdef __Q9_NATIVE64__
        memcpy(found, entry->md_name, sizeof found);
        found[sizeof found - 1] = 0;
#else
        u_module_name((uint32_t)entry->md_mptr, found);
#endif
        if (strcmp(found, name) == 0) return 1;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    search_kind
// Description: Print every existing file of a name in the directories of a kind.
// Parameter:   int kind                                KIND_*
//              const char *name                        command name
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void search_kind(int kind, const char *name)
{
    const char *const *suffixes;
    char candidate[U_PATH_MAX];
    char file[U_PATH_MAX];
    int index;
    int suffix;

    suffixes = kind == KIND_MANUAL ? manual_suffixes : kind == KIND_SOURCE ? source_suffixes : 0;
    for (index = 0; index < search[kind].count; ++index) {
        if (suffixes == 0) {
            if (u_join(file, search[kind].names[index], name) && exists(file)) printf(" %s", file);
            continue;
        }
        for (suffix = 0; suffixes[suffix] != 0; ++suffix) {
            if (strlen(name) + strlen(suffixes[suffix]) >= sizeof candidate) continue;
            strcpy(candidate, name);
            strcat(candidate, suffixes[suffix]);
            if (u_join(file, search[kind].names[index], candidate) && exists(file))
                printf(" %s", file);
        }
    }
    if (kind == KIND_BINARY && in_memory(name)) printf(" %s (module)", name);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and directory lists, then report every name.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *text;
    int custom[KINDS];
    int list_kind = -1;
    int names = 0;
    int kind;
    int arg;
    u_int32 size = sizeof module_directory;

    memset(custom, 0, sizeof custom);
    memset(want, 0, sizeof want);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] != '-') continue;
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'b': want[KIND_BINARY] = 1; break;
            case 'm': want[KIND_MANUAL] = 1; break;
            case 's': want[KIND_SOURCE] = 1; break;
            case 'B': custom[KIND_BINARY] = 1; break;
            case 'M': custom[KIND_MANUAL] = 1; break;
            case 'S': custom[KIND_SOURCE] = 1; break;
            case 'f': break;
            case 'u': break;
            default: return u_bad_option("whereis", *text);
            }
        }
    }
    if (!want[KIND_BINARY] && !want[KIND_MANUAL] && !want[KIND_SOURCE]) {
        want[KIND_BINARY] = 1;
        want[KIND_MANUAL] = 1;
        want[KIND_SOURCE] = 1;
    }
    // directory lists after -B/-M/-S up to -f or the next option
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] == '-') {
            list_kind = -1;
            if (strchr(text, 'B') != NULL) list_kind = KIND_BINARY;
            else if (strchr(text, 'M') != NULL) list_kind = KIND_MANUAL;
            else if (strchr(text, 'S') != NULL) list_kind = KIND_SOURCE;
            continue;
        }
        if (list_kind >= 0) add_dir(list_kind, text);
    }
    if (!custom[KIND_BINARY]) {
        add_list(KIND_BINARY, getenv("PATH"), path_copy);
        add_dir(KIND_BINARY, "/dd/CMDS");
    }
    if (!custom[KIND_MANUAL]) {
        add_list(KIND_MANUAL, getenv("MANPATH"), man_copy);
        add_dir(KIND_MANUAL, "/dd/SYS/MAN");
    }
    if (!custom[KIND_SOURCE]) add_dir(KIND_SOURCE, "/dd/SRC");
    if (_os_get_moddir(module_directory, &size) == 0)
        module_count = (int)(size / sizeof(struct mod_dir));
    if (module_count > DIR_ENTRIES) module_count = DIR_ENTRIES;
    list_kind = -1;
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] == '-') {
            list_kind = -1;
            if (strchr(text, 'B') != NULL || strchr(text, 'M') != NULL || strchr(text, 'S') != NULL)
                list_kind = 1;
            continue;
        }
        if (list_kind >= 0) continue;
        ++names;
        printf("%s:", text);
        for (kind = 0; kind < KINDS; ++kind)
            if (want[kind]) search_kind(kind, text);
        fputs(U_NL, stdout);
    }
    if (names == 0) {
        fputs("whereis: not enough arguments" U_NL "Try 'whereis -?' for more information." U_NL,
              stderr);
        return 2;
    }
    return 0;
}
