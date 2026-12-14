//-------------------------------------------------------------------------------------------------
// File:        du.c
//
// Description: Estimate file space usage (UNIX du): sizes of directory trees in KiB, bytes or
//              human-readable form, with all files, summary, depth limit and grand total.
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
// 26-12-13| 0.11| File-scope variables in struct q9_globals (Q9G) for x86 and ESP32        | afoe
//---------+-----+--------------------------------------------------------------------------+------

#include <dir.h>
#include <UNIX/stat.h>
#include "../common/unix.h"

#define SECTOR_BYTES    256     // allocation unit: sizes are rounded up to whole sectors
#define MAX_DEPTH       32      // directory levels followed at most
#define NO_LIMIT        1000    // depth limit without -d/-s

// Command line options.
struct options {
    int all;                    // -a: also print files
    int summarize;              // -s: only the total of each argument
    int human;                  // -h
    int bytes;                  // -b: apparent size in bytes
    int total;                  // -c: grand total
    int max_depth;              // -d N
};

#include "../../include/q9_globals.h"

struct q9_globals {
    struct options options;
};
Q9_GLOBALS_DEFINE;

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    du [-abchks] [-d N] [file ...]" U_NL, stdout);
    fputs("Purpose:  summarize disk usage of each file, recursively for directories" U_NL, stdout);
    fputs("     -a     write counts for all files, not just directories" U_NL, stdout);
    fputs("     -b     apparent size in bytes (file lengths, not sectors)" U_NL, stdout);
    fputs("     -c     produce a grand total" U_NL, stdout);
    fputs("     -d N   print the total for a directory only if it is N or fewer levels" U_NL,
          stdout);
    fputs("            below the command line argument" U_NL, stdout);
    fputs("     -h     print sizes in human readable format (e.g., 1K 234M 2G)" U_NL, stdout);
    fputs("     -k     sizes in KiB (default)" U_NL, stdout);
    fputs("     -s     display only a total for each argument" U_NL, stdout);
    fputs("Sizes count file lengths rounded up to 256-byte sectors." U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    usage_of
// Description: Space of one file: its length (-b) or the length rounded up to sectors.
// Parameter:   const struct stat *info                 status of the file
// Return:      uint32_t                                bytes
//-------------------------------------------------------------------------------------------------
static uint32_t usage_of(const struct stat *info)
{
    uint32_t length = (uint32_t)info->st_size;
    if (Q9G.options.bytes) return length;
    return (length + SECTOR_BYTES - 1) / SECTOR_BYTES * SECTOR_BYTES;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_size
// Description: Print one result line "size<TAB>path".
// Parameter:   uint32_t bytes                          space in bytes
//              const char *path                        path
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_size(uint32_t bytes, const char *path)
{
    char text[16];

    if (Q9G.options.human) u_human(bytes, text);
    else if (Q9G.options.bytes) sprintf(text, "%u", (unsigned int)bytes);
    else sprintf(text, "%u", (unsigned int)((bytes + U_KILO - 1) / U_KILO));
    printf("%s\t%s" U_NL, text, path);
}

//-------------------------------------------------------------------------------------------------
// Function:    walk
// Description: Sum the space of a file or directory tree and print the lines the options ask
//              for.
// Parameter:   const char *path                        file or directory
//              int depth                               level below the command line argument
//              int *status                             set to 1 on an error
// Return:      uint32_t                                space in bytes
//-------------------------------------------------------------------------------------------------
static uint32_t walk(const char *path, int depth, int *status)
{
    struct stat info;
    DIR *directory;
    struct direct *found;
    char child[U_PATH_MAX];
    uint32_t total;

    if (stat(path, &info) != 0) {
        u_fail("du", "cannot access", path, 0);
        *status = 1;
        return 0;
    }
    total = usage_of(&info);
    if (!(info.st_mode & S_IFDIR)) {
        if ((Q9G.options.all && !Q9G.options.summarize && depth <= Q9G.options.max_depth) || depth == 0)
            print_size(total, path);
        return total;
    }
    if (depth < MAX_DEPTH) {
        directory = opendir(path);
        if (directory == NULL) {
            u_fail("du", "cannot read directory", path, 0);
            *status = 1;
        } else {
            while ((found = readdir(directory)) != NULL) {
                if (found->d_name[0] == 0 || strcmp(found->d_name, ".") == 0 ||
                    strcmp(found->d_name, "..") == 0)
                    continue;
                if (!u_join(child, path, found->d_name)) continue;
                total += walk(child, depth + 1, status);
            }
            closedir(directory);
        }
    }
    if (depth <= Q9G.options.max_depth) print_size(total, path);
    return total;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and summarize every argument (default: current directory).
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error, 2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *text;
    uint32_t grand = 0;
    int status = 0;
    int names = 0;
    int arg;

    memset(&Q9G, 0, sizeof Q9G);                // the tool storage is not cleared (x86, ESP32)
    memset(&Q9G.options, 0, sizeof Q9G.options);
    Q9G.options.max_depth = NO_LIMIT;
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] != '-' || text[1] == 0) continue;
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'a': Q9G.options.all = 1; break;
            case 'b': Q9G.options.bytes = 1; break;
            case 'c': Q9G.options.total = 1; break;
            case 'h': Q9G.options.human = 1; break;
            case 'k': Q9G.options.bytes = 0; Q9G.options.human = 0; break;
            case 's': Q9G.options.summarize = 1; break;
            case 'd':
                if (text[1] != 0) Q9G.options.max_depth = atoi(text + 1);
                else if (arg + 1 < argc) Q9G.options.max_depth = atoi(argv[++arg]);
                else {
                    fputs("du: option -d needs a number" U_NL, stderr);
                    return 2;
                }
                text = " ";
                break;
            default: return u_bad_option("du", *text);
            }
            if (*text == ' ') break;
        }
    }
    if (Q9G.options.summarize) Q9G.options.max_depth = 0;
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (strcmp(text, "-d") == 0) { ++arg; continue; }
        if (text[0] == '-' && text[1] != 0) continue;
        ++names;
        grand += walk(text, 0, &status);
    }
    if (names == 0) grand += walk(".", 0, &status);
    if (Q9G.options.total) print_size(grand, "total");
    return status;
}
