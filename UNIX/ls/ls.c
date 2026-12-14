//-------------------------------------------------------------------------------------------------
// File:        ls.c
//
// Description: List directory contents (UNIX ls): columns or one name per line, long format,
//              hidden files, sorting by name, size or time, recursion and type marks.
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
#include <time.h>
#include <UNIX/stat.h>
#include "../common/unix.h"

#define SCREEN_WIDTH    80      // width for the column format
#define MAX_DEPTH       32      // directory levels followed with -R at most
#define HALF_YEAR       15778800 // seconds: older times show the year instead of the clock
#define SECTOR_BYTES    256     // sizes for -s are rounded up to sectors, then shown in KiB

// One listed name.
struct entry {
    char name[34];              // name of the entry
    char path[U_PATH_MAX];      // path used for stat
    struct stat info;           // status
    int valid;                  // 1 if stat succeeded
};

// Command line options.
struct options {
    int all;                    // -a: also names starting with '.', including . and ..
    int almost_all;             // -A: like -a without . and ..
    int long_format;            // -l
    int one_per_line;           // -1
    int directory;              // -d: list directories themselves
    int classify;               // -F: append / and *
    int slash;                  // -p: append / to directories
    int human;                  // -h: sizes with K, M, G
    int inode;                  // -i: file descriptor sector
    int numeric;                // -n: owner as group.user
    int reverse;                // -r
    int recursive;              // -R
    int sizes;                  // -s: allocated size in KiB
    int by_size;                // -S
    int by_time;                // -t
    int unsorted;               // -f: directory order, implies -a
};

#include "../../include/q9_globals.h"

struct q9_globals {
    struct options options;
    time_t now;
    int printed_something;   // a listing was printed before (for the blank line)
    int cache_valid;         // cached_name holds the name of cached_group.cached_user
    unsigned int cached_group;
    unsigned int cached_user;
    char cached_name[U_NAME_MAX];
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
    fputs("Usage:    ls [-1aACdfFhilnpRrsSt] [file ...]" U_NL, stdout);
    fputs("Purpose:  list directory contents (default: current directory)" U_NL, stdout);
    fputs("     -1   list one file per line" U_NL, stdout);
    fputs("     -a   do not ignore entries starting with ." U_NL, stdout);
    fputs("     -A   like -a, but without . and .." U_NL, stdout);
    fputs("     -C   list entries in columns (default)" U_NL, stdout);
    fputs("     -d   list directories themselves, not their contents" U_NL, stdout);
    fputs("     -f   do not sort, list in directory order (implies -a)" U_NL, stdout);
    fputs("     -F   append indicator (/ directory, * executable)" U_NL, stdout);
    fputs("     -h   with -l and -s, print sizes like 1K 234M 2G" U_NL, stdout);
    fputs("     -i   print the file descriptor sector (inode) of each file" U_NL, stdout);
    fputs("     -l   use a long listing format" U_NL, stdout);
    fputs("     -n   like -l, but list the owner as group.user" U_NL, stdout);
    fputs("     -p   append / to directories" U_NL, stdout);
    fputs("     -r   reverse order while sorting" U_NL, stdout);
    fputs("     -R   list subdirectories recursively" U_NL, stdout);
    fputs("     -s   print the allocated size of each file, in KiB" U_NL, stdout);
    fputs("     -S   sort by file size, largest first" U_NL, stdout);
    fputs("     -t   sort by modification time, newest first" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    is_directory
// Description: Check whether an entry is a directory.
// Parameter:   const struct entry *item                entry
// Return:      int                                     1 for a directory
//-------------------------------------------------------------------------------------------------
static int is_directory(const struct entry *item)
{
    return item->valid && (item->info.st_mode & S_IFDIR) != 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    kib
// Description: Allocated size of an entry in KiB (file length rounded up to sectors).
// Parameter:   const struct entry *item                entry
// Return:      uint32_t                                KiB
//-------------------------------------------------------------------------------------------------
static uint32_t kib(const struct entry *item)
{
    uint32_t bytes = (uint32_t)item->info.st_size;
    uint32_t sectors = (bytes + SECTOR_BYTES - 1) / SECTOR_BYTES;
    return (sectors * SECTOR_BYTES + U_KILO - 1) / U_KILO;
}

//-------------------------------------------------------------------------------------------------
// Function:    before
// Description: Sort order of two entries as the options say.
// Parameter:   const struct entry *a                   first entry
//              const struct entry *b                   second entry
// Return:      int                                     1 if a is listed before b
//-------------------------------------------------------------------------------------------------
static int before(const struct entry *a, const struct entry *b)
{
    int order = 0;

    if (Q9G.options.by_size && a->info.st_size != b->info.st_size)
        order = a->info.st_size > b->info.st_size ? -1 : 1;
    else if (Q9G.options.by_time && a->info.st_mtime != b->info.st_mtime)
        order = a->info.st_mtime > b->info.st_mtime ? -1 : 1;
    if (order == 0) order = strcmp(a->name, b->name);
    if (Q9G.options.reverse) order = -order;
    return order < 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    sort_entries
// Description: Sort a list of entries (insertion sort on an index table).
// Parameter:   struct entry *items                     entries
//              int *order                              receives the sorted indexes
//              int count                               number of entries
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void sort_entries(struct entry *items, int *order, int count)
{
    int index;
    int slot;
    int value;

    for (index = 0; index < count; ++index) order[index] = index;
    if (Q9G.options.unsorted) return;
    for (index = 1; index < count; ++index) {
        value = order[index];
        for (slot = index; slot > 0 && before(&items[value], &items[order[slot - 1]]); --slot)
            order[slot] = order[slot - 1];
        order[slot] = value;
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    mark
// Description: Indicator character of -F/-p for an entry.
// Parameter:   const struct entry *item                entry
// Return:      int                                     character, 0 for none
//-------------------------------------------------------------------------------------------------
static int mark(const struct entry *item)
{
    if ((Q9G.options.classify || Q9G.options.slash) && is_directory(item)) return '/';
    if (Q9G.options.classify && item->valid && (item->info.st_mode & (S_IEXEC | S_IOEXEC)) != 0)
        return '*';
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_time
// Description: Print a modification time as "Mon dd HH:MM", or "Mon dd  YYYY" if it is more
//              than half a year away from now.
// Parameter:   time_t when                             time
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_time(time_t when)
{
    struct tm *parts = localtime(&when);
    int32_t distance = (int32_t)(Q9G.now - when);

    if (parts == NULL) {
        fputs("?            ", stdout);
        return;
    }
    printf("%s %2d ", u_month_names[parts->tm_mon % 12], parts->tm_mday);
    if (distance > HALF_YEAR || distance < -HALF_YEAR) printf(" %4d", parts->tm_year + 1900);
    else printf("%02d:%02d", parts->tm_hour, parts->tm_min);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_long
// Description: Print one entry in the long format.
// Parameter:   const struct entry *item                entry
//              int size_width                          width of the size column
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_long(const struct entry *item, int size_width)
{
    char mode[11];
    char size[16];
    int marker;

    if (Q9G.options.inode) printf("%7u ", (unsigned int)item->info.st_ino);
    if (Q9G.options.sizes) {
        if (Q9G.options.human) {
            u_human(kib(item) * U_KILO, size);
            printf("%5s ", size);
        } else {
            printf("%4u ", (unsigned int)kib(item));
        }
    }
    if (!item->valid) {
        printf("?????????? ? ?        ?        %*s ?            %s" U_NL, size_width, "?",
               item->name);
        return;
    }
    u_mode_string(item->info.st_mode, mode);
    if (Q9G.options.numeric) {
        sprintf(Q9G.cached_name, "%u.%u", (unsigned int)item->info.st_gid,
                (unsigned int)item->info.st_uid);
        Q9G.cache_valid = 0;
    } else if (!Q9G.cache_valid || item->info.st_gid != Q9G.cached_group ||
               item->info.st_uid != Q9G.cached_user) {
        Q9G.cache_valid = 1;
        Q9G.cached_group = item->info.st_gid;
        Q9G.cached_user = item->info.st_uid;
        u_user_name(Q9G.cached_group, Q9G.cached_user, Q9G.cached_name);
    }
    if (Q9G.options.human) u_human((uint32_t)item->info.st_size, size);
    else sprintf(size, "%u", (unsigned int)item->info.st_size);
    printf("%s %2u %-8s %-5u %*s ", mode, (unsigned int)item->info.st_nlink, Q9G.cached_name,
           (unsigned int)item->info.st_gid, size_width, size);
    print_time(item->info.st_mtime);
    printf(" %s", item->name);
    marker = mark(item);
    if (marker) putchar(marker);
    fputs(U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_entries
// Description: Print a list of entries in the selected format.
// Parameter:   struct entry *items                     entries
//              int count                               number of entries
//              int with_total                          1: print the "total" line (-l, -s)
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_entries(struct entry *items, int count, int with_total)
{
    int *order;
    int index;
    int width = 0;
    int size_width = 1;
    int length;
    int columns;
    int rows;
    int row;
    int column;
    int item;
    int marker;
    uint32_t total = 0;
    char text[16];
    struct entry *shown;

    if (count == 0) return;
    order = (int *)malloc((size_t)count * sizeof(int));
    if (order == NULL) {
        fputs("ls: out of memory" U_NL, stderr);
        return;
    }
    sort_entries(items, order, count);
    for (index = 0; index < count; ++index) {
        shown = &items[index];
        total += kib(shown);
        length = (int)strlen(shown->name) + (mark(shown) ? 1 : 0);
        if (length > width) width = length;
        if (Q9G.options.human) u_human((uint32_t)shown->info.st_size, text);
        else sprintf(text, "%u", (unsigned int)shown->info.st_size);
        length = (int)strlen(text);
        if (length > size_width) size_width = length;
    }
    if (with_total && (Q9G.options.long_format || Q9G.options.sizes)) {
        if (Q9G.options.human) {
            u_human(total * U_KILO, text);
            printf("total %s" U_NL, text);
        } else {
            printf("total %u" U_NL, (unsigned int)total);
        }
    }
    if (Q9G.options.long_format) {
        for (index = 0; index < count; ++index) print_long(&items[order[index]], size_width);
        free((char *)order);
        return;
    }
    if (Q9G.options.inode) width += 8;
    if (Q9G.options.sizes) width += Q9G.options.human ? 6 : 5;
    columns = Q9G.options.one_per_line ? 1 : SCREEN_WIDTH / (width + 2);
    if (columns < 1) columns = 1;
    rows = (count + columns - 1) / columns;
    for (row = 0; row < rows; ++row) {
        for (column = 0; column < columns; ++column) {
            item = column * rows + row;
            if (item >= count) break;
            shown = &items[order[item]];
            length = 0;
            if (Q9G.options.inode) length += printf("%7u ", (unsigned int)shown->info.st_ino);
            if (Q9G.options.sizes) {
                if (Q9G.options.human) {
                    u_human(kib(shown) * U_KILO, text);
                    length += printf("%5s ", text);
                } else {
                    length += printf("%4u ", (unsigned int)kib(shown));
                }
            }
            fputs(shown->name, stdout);
            length += (int)strlen(shown->name);
            marker = mark(shown);
            if (marker) {
                putchar(marker);
                ++length;
            }
            if (column + 1 < columns && item + rows < count)
                while (length++ < width + 2) putchar(' ');
        }
        fputs(U_NL, stdout);
    }
    free((char *)order);
}

//-------------------------------------------------------------------------------------------------
// Function:    directory_address
// Description: Descriptor address of a file from the entry in its directory (stat does not
//              report it), for -i on names from the command line.
// Parameter:   const char *path                        file
// Return:      int32_t                                 address, 0 if not found
//-------------------------------------------------------------------------------------------------
static int32_t directory_address(const char *path)
{
    char parent[U_PATH_MAX];
    const char *name = u_base(path);
    DIR *directory;
    struct direct *found;
    int32_t address = 0;
    size_t length = (size_t)(name - path);

    if (length >= sizeof parent) return 0;
    memcpy(parent, path, length);
    parent[length] = 0;
    if (length == 0) strcpy(parent, ".");
    directory = opendir(parent);
    if (directory == NULL) return 0;
    while ((found = readdir(directory)) != NULL) {
        if (strcmp(found->d_name, name) == 0) {
            address = (int32_t)found->d_addr;
            break;
        }
    }
    closedir(directory);
    return address;
}

//-------------------------------------------------------------------------------------------------
// Function:    add_entry
// Description: Append an entry to a growing list and read its status.
// Parameter:   struct entry **items                    list, may be reallocated
//              int *count                              number of entries, incremented
//              int *capacity                           capacity of the list
//              const char *name                        name shown
//              const char *path                        path for stat
//              int32_t address                         descriptor address from the directory
//                                                      entry (0 if unknown), for -i
// Return:      int                                     1 on success, 0 if out of memory
//-------------------------------------------------------------------------------------------------
static int add_entry(struct entry **items, int *count, int *capacity, const char *name,
                     const char *path, int32_t address)
{
    struct entry *grown;
    struct entry *item;

    if (*count == *capacity) {
        *capacity = *capacity > 0 ? *capacity * 2 : 32;
        grown = (struct entry *)realloc((char *)*items, (size_t)*capacity * sizeof(struct entry));
        if (grown == NULL) return 0;
        *items = grown;
    }
    grown = *items;
    item = grown + *count;
    strncpy(item->name, name, sizeof item->name - 1);
    item->name[sizeof item->name - 1] = 0;
    strncpy(item->path, path, sizeof item->path - 1);
    item->path[sizeof item->path - 1] = 0;
    item->valid = stat(path, &item->info) == 0;
    if (!item->valid) memset(&item->info, 0, sizeof item->info);
    if (item->info.st_ino == 0 && address == 0 && Q9G.options.inode) address = directory_address(path);
    if (item->info.st_ino == 0) item->info.st_ino = address;
    *count = *count + 1;
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    list_directory
// Description: List the contents of a directory, then its subdirectories with -R.
// Parameter:   const char *path                        directory
//              int with_header                         1: print "path:" first
//              int depth                               recursion depth
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int list_directory(const char *path, int with_header, int depth)
{
    DIR *directory;
    struct direct *found;
    struct entry *items = NULL;
    int count = 0;
    int capacity = 0;
    int index;
    int status = 0;
    char child[U_PATH_MAX];

    directory = opendir(path);
    if (directory == NULL) {
        u_fail("ls", "cannot open directory", path, 0);
        return 1;
    }
    while ((found = readdir(directory)) != NULL) {
        if (found->d_name[0] == 0) continue;
        if (found->d_name[0] == '.') {
            if (!Q9G.options.all && !Q9G.options.almost_all) continue;
            if (!Q9G.options.all && (strcmp(found->d_name, ".") == 0 || strcmp(found->d_name, "..") == 0))
                continue;
        }
        if (!u_join(child, path, found->d_name)) continue;
        if (!add_entry(&items, &count, &capacity, found->d_name, child, (int32_t)found->d_addr)) {
            fputs("ls: out of memory" U_NL, stderr);
            status = 1;
            break;
        }
    }
    closedir(directory);
    if (with_header) {
        if (Q9G.printed_something) fputs(U_NL, stdout);
        printf("%s:" U_NL, path);
    }
    print_entries(items, count, 1);
    Q9G.printed_something = 1;
    if (Q9G.options.recursive && depth < MAX_DEPTH) {
        int *order = (int *)malloc((size_t)(count > 0 ? count : 1) * sizeof(int));
        if (order != NULL) {
            sort_entries(items, order, count);
            for (index = 0; index < count; ++index) {
                struct entry *item = &items[order[index]];
                if (!is_directory(item) || strcmp(item->name, ".") == 0 || strcmp(item->name, "..") == 0)
                    continue;
                status |= list_directory(item->path, 1, depth + 1);
            }
            free((char *)order);
        }
    }
    free((char *)items);
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options, list the named files first and then the named directories.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on minor, 2 on serious
//                                                      trouble (as UNIX ls)
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct entry *files = NULL;
    struct entry *dirs = NULL;
    int file_count = 0;
    int file_capacity = 0;
    int dir_count = 0;
    int dir_capacity = 0;
    int names = 0;
    int status = 0;
    int arg;
    int index;
    int *order;
    const char *text;
    struct stat info;

    memset(&Q9G, 0, sizeof Q9G);                // the tool storage is not cleared (x86, ESP32)
    memset(&Q9G.options, 0, sizeof Q9G.options);
    Q9G.now = time((time_t *)0);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] != '-' || text[1] == 0) continue;
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case '1': Q9G.options.one_per_line = 1; Q9G.options.long_format = 0; break;
            case 'a': Q9G.options.all = 1; break;
            case 'A': Q9G.options.almost_all = 1; break;
            case 'C': Q9G.options.one_per_line = 0; Q9G.options.long_format = 0; break;
            case 'd': Q9G.options.directory = 1; break;
            case 'f': Q9G.options.unsorted = 1; Q9G.options.all = 1; break;
            case 'F': Q9G.options.classify = 1; break;
            case 'h': Q9G.options.human = 1; break;
            case 'i': Q9G.options.inode = 1; break;
            case 'l': Q9G.options.long_format = 1; break;
            case 'n': Q9G.options.numeric = 1; Q9G.options.long_format = 1; break;
            case 'p': Q9G.options.slash = 1; break;
            case 'r': Q9G.options.reverse = 1; break;
            case 'R': Q9G.options.recursive = 1; break;
            case 's': Q9G.options.sizes = 1; break;
            case 'S': Q9G.options.by_size = 1; break;
            case 't': Q9G.options.by_time = 1; break;
            default: return u_bad_option("ls", *text);
            }
        }
    }
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] == '-' && text[1] != 0) continue;
        ++names;
        if (stat(text, &info) != 0) {
            u_fail("ls", "cannot access", text, 0);
            status = 2;
            continue;
        }
        if ((info.st_mode & S_IFDIR) && !Q9G.options.directory)
            add_entry(&dirs, &dir_count, &dir_capacity, text, text, 0);
        else
            add_entry(&files, &file_count, &file_capacity, text, text, 0);
    }
    if (names == 0) {
        if (Q9G.options.directory) add_entry(&files, &file_count, &file_capacity, ".", ".", 0);
        else add_entry(&dirs, &dir_count, &dir_capacity, ".", ".", 0);
    }
    if (file_count > 0) {
        print_entries(files, file_count, 0);
        Q9G.printed_something = 1;
    }
    if (dir_count > 0) {
        order = (int *)malloc((size_t)dir_count * sizeof(int));
        if (order == NULL) return 2;
        sort_entries(dirs, order, dir_count);
        for (index = 0; index < dir_count; ++index)
            if (list_directory(dirs[order[index]].path, names > 1 || file_count > 0 || Q9G.options.recursive, 0))
                status = status ? status : 1;
        free((char *)order);
    }
    return status;
}
