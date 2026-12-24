//-------------------------------------------------------------------------------------------------
// File:        version.c
//
// Description: Print system information (UNIX version/uname): operating system name, host
//              name, kernel release (edition and revision of the kernel module), version (edition
//              of the init module) and machine. Options as uname: -a, -s, -n, -r, -v, -m.
// Owner:       afoe / ada
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-08| 0.10| Initial version                                                          | ada
//---------+-----+--------------------------------------------------------------------------+------

#ifdef Q9_NATIVE_PROGRAM
#include <programs/user.h>
#include "native_cpu.h"
#include "q9help.h"

/* The native console ABI exposes a build string and a 100 Hz tick count. */
int q9a_program(const char *args, const struct q9a_fork_params *startup)
{
    if (startup && q9_help_requested(args, startup->param_size)) {
        put("Usage: version\rPurpose: Show the system version.\r");
        return 0;
    }
    put(Q9_NATIVE_VERSION "\r\n");
    return 0;
}
#else
#define UNIX_PROCESSES
#include "../common/unix.h"

#define DIR_ENTRIES     256     // module directory entries copied with Q$GModDr
#define SHOW_SYSTEM     1       // -s
#define SHOW_NODE       2       // -n
#define SHOW_RELEASE    4       // -r
#define SHOW_VERSION    8       // -v
#define SHOW_MACHINE    16      // -m
#define SHOW_ALL        31      // -a

#ifdef __Q9_X86__
#define MACHINE_NAME    "i386"
#else
#define MACHINE_NAME    "m68k"
#endif

extern int gethostname(char *name, int length);

static struct mod_dir module_directory[DIR_ENTRIES];

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    version [-amnrsv]" U_NL, stdout);
    fputs("Purpose:  print system information (without options: all)" U_NL, stdout);
    fputs("     -a   print all information" U_NL, stdout);
    fputs("     -m   print the machine (CPU family)" U_NL, stdout);
    fputs("     -n   print the network node host name" U_NL, stdout);
    fputs("     -r   print the kernel release (edition.revision of the kernel module)" U_NL,
          stdout);
    fputs("     -s   print the operating system name" U_NL, stdout);
    fputs("     -v   print the system version (edition of the init module)" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    module_edition
// Description: Edition and revision of a module in the module directory.
// Parameter:   const char *wanted                      module name
//              int count                               entries in module_directory
//              char *out                               receives "edition.revision" or "unknown"
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void module_edition(const char *wanted, int count, char *out)
{
    mh_com header;
    char name[U_NAME_MAX];
    int index;
    struct mod_dir *entry;

    strcpy(out, "unknown");
    for (index = 0; index < count; ++index) {
        entry = module_directory + index;
        if (entry->md_mptr == NULL) continue;
        if (_unix_cpymem(U_SYSTEM_MEMORY, sizeof header, entry->md_mptr, &header) != 0) continue;
        if (header._msync != MODSYNC) continue;
        u_module_name((uint32_t)entry->md_mptr, name);
        if (strcmp(name, wanted) != 0) continue;
        sprintf(out, "%u.%u", (unsigned int)header._medit, (unsigned int)(header._mattrev & 0xFF));
        return;
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and print the selected fields on one line.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *text;
    char host[64];
    char release[24];
    char version[24];
    u_int32 size = sizeof module_directory;
    int count = 0;
    int show = 0;
    int first = 1;
    int arg;

    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] != '-') {
            fprintf(stderr, "version: extra operand '%s'" U_NL, text);
            return 2;
        }
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'a': show |= SHOW_ALL; break;
            case 'm': show |= SHOW_MACHINE; break;
            case 'n': show |= SHOW_NODE; break;
            case 'r': show |= SHOW_RELEASE; break;
            case 's': show |= SHOW_SYSTEM; break;
            case 'v': show |= SHOW_VERSION; break;
            default: return u_bad_option("version", *text);
            }
        }
    }
    if (show == 0) show = SHOW_ALL;
    if (_os_get_moddir(module_directory, &size) == 0) count = (int)(size / sizeof(struct mod_dir));
    if (count > DIR_ENTRIES) count = DIR_ENTRIES;
    if (gethostname(host, sizeof host) != 0 || host[0] == 0) strcpy(host, "localhost");
    module_edition("kernel", count, release);
    module_edition("init", count, version);
    if (show & SHOW_SYSTEM) { printf("%sQ9", first ? "" : " "); first = 0; }
    if (show & SHOW_NODE) { printf("%s%s", first ? "" : " ", host); first = 0; }
    if (show & SHOW_RELEASE) { printf("%s%s", first ? "" : " ", release); first = 0; }
    if (show & SHOW_VERSION) { printf("%s%s", first ? "" : " ", version); first = 0; }
    if (show & SHOW_MACHINE) { printf("%s%s", first ? "" : " ", MACHINE_NAME); first = 0; }
    fputs(U_NL, stdout);
    return 0;
}
#endif
