//-------------------------------------------------------------------------------------------------
// File:        tree.c
//
// Description: List the contents of directories in a tree-like format (UNIX tree), drawn with
//              ASCII characters, with hidden files, directories only, depth limit, full paths,
//              sizes and sorting options and a closing count of directories and files.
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

static struct options options;
static int32_t directories;     // directories listed
static int32_t files;           // files listed
static char prefix[MAX_DEPTH * PREFIX_STEP + 1];    // drawing of the levels above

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
    fputs("     -a          all files are listed (also names starting with .)" U_NL, stdout);
    fputs("     -d          list directories only" U_NL, stdout);
    fputs("     -f          print the full path prefix for each file" U_NL, stdout);
    fputs("     -h          print the size in a more human readable way (implies -s)" U_NL,
          stdout);
    fputs("     -i          do not print indentation lines" U_NL, stdout);
    fputs("     -L level    descend only level directories deep" U_NL, stdout);
    fputs("     -r          sort in reverse alphabetic order" U_NL, stdout);
    fputs("     -s          print the size in bytes of each file" U_NL, stdout);
    fputs("     -t          sort files by last modification time" U_NL, stdout);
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

    if (options.by_time && a->info.st_mtime != b->info.st_mtime)
        order = a->info.st_mtime > b->info.st_mtime ? -1 : 1;
    if (order == 0) order = strcmp(a->name, b->name);
    if (options.reverse) order = -order;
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
        if (found->d_name[0] == '.' && !options.all) continue;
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
        if (options.dirs_only && !(item->valid && (item->info.st_mode & S_IFDIR))) continue;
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
        if (!options.no_indent) fputs(prefix, stdout);
        printf("[error opening dir]" U_NL);
        return;
    }
    for (index = 0; index < count; ++index) {
        item = nodes + index;
        last = index == count - 1;
        is_dir = item->valid && (item->info.st_mode & S_IFDIR) != 0;
        if (!options.no_indent) {
            fputs(prefix, stdout);
            fputs(last ? "`-- " : "|-- ", stdout);
        }
        if (options.sizes) {
            if (options.human) u_human((uint32_t)item->info.st_size, size);
            else sprintf(size, "%u", (unsigned int)item->info.st_size);
            printf("[%7s]  ", size);
        }
        if (!u_join(child, path, item->name)) child[0] = 0;
        printf("%s" U_NL, options.full_path ? child : item->name);
        if (is_dir) ++directories;
        else ++files;
        if (is_dir && child[0] != 0 && depth < MAX_DEPTH &&
            (options.levels == 0 || depth < options.levels)) {
            strcat(prefix, last ? "    " : "|   ");
            print_tree(child, depth + 1);
            prefix[strlen(prefix) - PREFIX_STEP] = 0;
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

    memset(&options, 0, sizeof options);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (strcmp(text, "--noreport") == 0) { options.no_report = 1; continue; }
        if (text[0] != '-' || text[1] == 0) continue;
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'a': options.all = 1; break;
            case 'd': options.dirs_only = 1; break;
            case 'f': options.full_path = 1; break;
            case 'h': options.human = 1; options.sizes = 1; break;
            case 'i': options.no_indent = 1; break;
            case 'r': options.reverse = 1; break;
            case 's': options.sizes = 1; break;
            case 't': options.by_time = 1; break;
            case 'L':
                if (text[1] != 0) options.levels = atoi(text + 1);
                else if (arg + 1 < argc) options.levels = atoi(argv[++arg]);
                if (options.levels < 1) {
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
        prefix[0] = 0;
        print_tree(text, 1);
    }
    if (!options.no_report) {
        if (options.dirs_only) printf(U_NL "%d director%s" U_NL, (int)directories,
                                      directories == 1 ? "y" : "ies");
        else printf(U_NL "%d director%s, %d file%s" U_NL, (int)directories,
                    directories == 1 ? "y" : "ies", (int)files, files == 1 ? "" : "s");
    }
    return status;
}
