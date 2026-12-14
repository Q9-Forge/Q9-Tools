//-------------------------------------------------------------------------------------------------
// File:        tree.c
//
// Description: List the contents of directories in a tree-like format (UNIX tree), drawn with
//              ASCII characters, with hidden files, directories only, depth limit, full paths,
//              sizes and sorting options and a closing count of directories and files.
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

#define MAX_DEPTH       32      // directory levels followed at most
#define PREFIX_STEP     4       // characters of the drawing per level

// One entry of a directory.
struct node {
    char name[34];              // entry name
    struct stat info;           // status
    int valid;                  // 1 if stat succeeded
};

// Command line options.
struct options {
    int all;                    // -a: also names starting with '.'
    int dirs_only;              // -d: list directories only
    int full_path;              // -f: print the full path of each entry
    int human;                  // -h: sizes with K, M, G (implies -s)
    int no_indent;              // -i: no drawing
    int levels;                 // -L N: descend at most N levels (0 = no limit)
    int sizes;                  // -s: print the size of each entry
    int reverse;                // -r: reverse alphabetic order
    int by_time;                // -t: sort by modification time
    int no_report;              // --noreport
};

#include "../../include/q9_globals.h"

struct q9_globals {
    struct options options;
    int32_t directories;     // directories listed
    int32_t files;           // files listed
    char prefix[MAX_DEPTH * PREFIX_STEP + 1];    // drawing of the levels above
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
    fputs("Usage:    tree [-adfhirst] [-L level] [--noreport] [directory ...]" U_NL, stdout);
    fputs("Purpose:  list directory contents as a tree (default: current directory)" U_NL, stdout);
    fputs("     -a          all Q9G.files are listed (also names starting with .)" U_NL, stdout);
    fputs("     -d          list Q9G.directories only" U_NL, stdout);
    fputs("     -f          print the full path Q9G.prefix for each file" U_NL, stdout);
    fputs("     -h          print the size in a more human readable way (implies -s)" U_NL,
          stdout);
    fputs("     -i          do not print indentation lines" U_NL, stdout);
    fputs("     -L level    descend only level Q9G.directories deep" U_NL, stdout);
    fputs("     -r          sort in reverse alphabetic order" U_NL, stdout);
    fputs("     -s          print the size in bytes of each file" U_NL, stdout);
    fputs("     -t          sort Q9G.files by last modification time" U_NL, stdout);
    fputs("     --noreport  omit the file and directory report at the end" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    before
// Description: Sort order of two nodes.
// Parameter:   const struct node *a                    first node
//              const struct node *b                    second node
// Return:      int                                     1 if a is listed before b
//-------------------------------------------------------------------------------------------------
static int before(const struct node *a, const struct node *b)
{
    int order = 0;

    if (Q9G.options.by_time && a->info.st_mtime != b->info.st_mtime)
        order = a->info.st_mtime > b->info.st_mtime ? -1 : 1;
    if (order == 0) order = strcmp(a->name, b->name);
    if (Q9G.options.reverse) order = -order;
    return order < 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    read_nodes
// Description: Read and sort the entries of a directory.
// Parameter:   const char *path                        directory
//              int *count                              receives the number of nodes
// Return:      struct node *                           nodes (free them), NULL on error
//-------------------------------------------------------------------------------------------------
static struct node *read_nodes(const char *path, int *count)
{
    DIR *directory;
    struct direct *found;
    struct node *nodes = NULL;
    struct node *grown;
    struct node *item;
    struct node held;
    int capacity = 0;
    int index;
    int slot;
    char child[U_PATH_MAX];

    *count = 0;
    directory = opendir(path);
    if (directory == NULL) return NULL;
    while ((found = readdir(directory)) != NULL) {
        if (found->d_name[0] == 0 || strcmp(found->d_name, ".") == 0 ||
            strcmp(found->d_name, "..") == 0)
            continue;
        if (found->d_name[0] == '.' && !Q9G.options.all) continue;
        if (!u_join(child, path, found->d_name)) continue;
        if (*count == capacity) {
            capacity = capacity > 0 ? capacity * 2 : 32;
            grown = (struct node *)realloc((char *)nodes, (size_t)capacity * sizeof(struct node));
            if (grown == NULL) break;
            nodes = grown;
        }
        item = nodes + *count;
        strncpy(item->name, found->d_name, sizeof item->name - 1);
        item->name[sizeof item->name - 1] = 0;
        item->valid = stat(child, &item->info) == 0;
        if (!item->valid) memset(&item->info, 0, sizeof item->info);
        if (Q9G.options.dirs_only && !(item->valid && (item->info.st_mode & S_IFDIR))) continue;
        *count = *count + 1;
    }
    closedir(directory);
    for (index = 1; index < *count; ++index) {
        memcpy(&held, nodes + index, sizeof held);
        for (slot = index; slot > 0 && before(&held, nodes + slot - 1); --slot)
            memcpy(nodes + slot, nodes + slot - 1, sizeof held);
        memcpy(nodes + slot, &held, sizeof held);
    }
    if (nodes == NULL) nodes = (struct node *)malloc(sizeof(struct node));
    return nodes;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_tree
// Description: Print the entries of a directory below its line, then descend.
// Parameter:   const char *path                        directory
//              int depth                               level (1 for the entries of the root)
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_tree(const char *path, int depth)
{
    struct node *nodes;
    struct node *item;
    int count;
    int index;
    int last;
    int is_dir;
    char child[U_PATH_MAX];
    char size[16];

    nodes = read_nodes(path, &count);
    if (nodes == NULL) {
        if (!Q9G.options.no_indent) fputs(Q9G.prefix, stdout);
        printf("[error opening dir]" U_NL);
        return;
    }
    for (index = 0; index < count; ++index) {
        item = nodes + index;
        last = index == count - 1;
        is_dir = item->valid && (item->info.st_mode & S_IFDIR) != 0;
        if (!Q9G.options.no_indent) {
            fputs(Q9G.prefix, stdout);
            fputs(last ? "`-- " : "|-- ", stdout);
        }
        if (Q9G.options.sizes) {
            if (Q9G.options.human) u_human((uint32_t)item->info.st_size, size);
            else sprintf(size, "%u", (unsigned int)item->info.st_size);
            printf("[%7s]  ", size);
        }
        if (!u_join(child, path, item->name)) child[0] = 0;
        printf("%s" U_NL, Q9G.options.full_path ? child : item->name);
        if (is_dir) ++Q9G.directories;
        else ++Q9G.files;
        if (is_dir && child[0] != 0 && depth < MAX_DEPTH &&
            (Q9G.options.levels == 0 || depth < Q9G.options.levels)) {
            strcat(Q9G.prefix, last ? "    " : "|   ");
            print_tree(child, depth + 1);
            Q9G.prefix[strlen(Q9G.prefix) - PREFIX_STEP] = 0;
        }
    }
    free((char *)nodes);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and print a tree for every directory argument.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error, 2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct stat info;
    const char *text;
    int names = 0;
    int status = 0;
    int arg;

    memset(&Q9G, 0, sizeof Q9G);                // the tool storage is not cleared (x86, ESP32)
    memset(&Q9G.options, 0, sizeof Q9G.options);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (strcmp(text, "--noreport") == 0) { Q9G.options.no_report = 1; continue; }
        if (text[0] != '-' || text[1] == 0) continue;
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'a': Q9G.options.all = 1; break;
            case 'd': Q9G.options.dirs_only = 1; break;
            case 'f': Q9G.options.full_path = 1; break;
            case 'h': Q9G.options.human = 1; Q9G.options.sizes = 1; break;
            case 'i': Q9G.options.no_indent = 1; break;
            case 'r': Q9G.options.reverse = 1; break;
            case 's': Q9G.options.sizes = 1; break;
            case 't': Q9G.options.by_time = 1; break;
            case 'L':
                if (text[1] != 0) Q9G.options.levels = atoi(text + 1);
                else if (arg + 1 < argc) Q9G.options.levels = atoi(argv[++arg]);
                if (Q9G.options.levels < 1) {
                    fputs("tree: Invalid level, must be greater than 0." U_NL, stderr);
                    return 2;
                }
                text = " ";
                break;
            default: return u_bad_option("tree", *text);
            }
            if (*text == ' ') break;
        }
    }
    for (arg = 1; arg <= argc; ++arg) {
        if (arg < argc) {
            text = argv[arg];
            if (strcmp(text, "-L") == 0) { ++arg; continue; }
            if (text[0] == '-' && text[1] != 0) continue;
        } else {
            if (names > 0) break;
            text = ".";
        }
        ++names;
        printf("%s" U_NL, text);
        if (stat(text, &info) != 0 || !(info.st_mode & S_IFDIR)) {
            printf("%s [error opening dir]" U_NL, text);
            status = 1;
            continue;
        }
        Q9G.prefix[0] = 0;
        print_tree(text, 1);
    }
    if (!Q9G.options.no_report) {
        if (Q9G.options.dirs_only) printf(U_NL "%d director%s" U_NL, (int)Q9G.directories,
                                      Q9G.directories == 1 ? "y" : "ies");
        else printf(U_NL "%d director%s, %d file%s" U_NL, (int)Q9G.directories,
                    Q9G.directories == 1 ? "y" : "ies", (int)Q9G.files, Q9G.files == 1 ? "" : "s");
    }
    return status;
}
