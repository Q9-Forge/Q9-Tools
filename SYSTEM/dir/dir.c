//-------------------------------------------------------------------------------------------------
// File:        dir.c
//
// Description: List the entries of RBF directories, optionally recursive or with file
//              details.
// Owner:       afoe / cla
// Version:     0.18
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-04| 0.10| Initial Version, first Shot                                              | cla
// 26-11-16| 0.11| Review, minor changes, add comments                                      | afoe
// 26-11-25| 0.12| Header layout as in all files, function headers completed                | cla
// 26-11-26| 0.13| Check combined path length before formatting into buffer in make_path    | gud
// 26-11-26| 0.14| Reword usage lines                                                       | gud
// 26-12-12| 0.15| OS-9000 entries: date from fd_mtime in the extended listing (dir_arm64.h)| cla
// 26-12-18| 0.16| 68k: support combined short options (-ae, -xae) and -x execution dir     | gud
// 27-01-02| 0.17| 64-bit, x86: directories of any size, -r goes on after an error           | cla
// 27-01-02| 0.18| 64-bit, x86: UTF-8 in names of OS-9000 directories                       | cla
//---------+-----+--------------------------------------------------------------------------+------

#include "../../include/q9_tool_abi.h"
#include <stdio.h>
#include "../../include/q9_error.h"
#if Q9_TOOL_RUNTIME
#include "dir_arm64.h"
#else
#include <dir.h>
#include <modes.h>
#include <rbf.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <UNIX/stat.h>

extern int stat(const char *, struct stat *);

struct entry_info {
    unsigned short mode;
    unsigned int uid;
    unsigned int gid;
    unsigned long size;
    int has_date;
    int year;
    int month;
    int day;
    int hour;
    int minute;
};

struct name_node {
    char *name;
    long address;
    struct name_node *next;
};

struct list_options {
    int all_files;
    int unformatted;
    int sorted;
    int extended;
    int show_dirs;
    int recursive;
    int no_descend;
    int execution;
    int max_depth;
};

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the command syntax and options to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   dir [<opts>] {<dir> [<opts>]}\015", stdout);
    fputs("Purpose: list entries of one or more directories\015", stdout);
    fputs("Options:\015", stdout);
    fputs("    -a        include entries starting with a dot\015", stdout);
    fputs("    -u        plain single-column output with full path\015", stdout);
    fputs("    -s        keep directory order without sorting\015", stdout);
    fputs("    -e        detailed listing with owner, date, flags, sector and size\015", stdout);
    fputs("    -n        do not descend into directory operands\015", stdout);
    fputs("    -r        descend into subdirectories recursively\015", stdout);
    fputs("    -r=<num>  limit recursion depth to <num> levels\015", stdout);
    fputs("    -x        resolve directory in the execution directory\015", stdout);
    fputs("    -d        append a trailing slash to directory names\015", stdout);
    fputs("    -z=<path> read directory names from <path>\015", stdout);
    fputs("    -z        read directory names from standard input\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    add_name
// Description: Insert a directory entry into the name list, alphabetically when
//              sorted is set, otherwise at the front.
// Parameter:   struct name_node *head                  first node of the list
//              const char *name                        entry name, copied
//              long address                            file descriptor sector of the entry
//              int sorted                              1 to keep the list sorted
// Return:      struct name_node *                      new first node; unchanged if out of memory
//-------------------------------------------------------------------------------------------------
static struct name_node *add_name(struct name_node *head, const char *name,
                                   long address, int sorted)
{
    struct name_node *node;
    struct name_node **place;
    struct name_node *current;

    node = (struct name_node *)malloc(sizeof *node);
    if (node == NULL)
        return head;
    node->name = (char *)malloc(strlen(name) + 1);
    if (node->name == NULL) {
        free((char *)node);
        return head;
    }
    strcpy(node->name, name);
    node->address = address;
    node->next = NULL;

    if (!sorted || head == NULL) {
        node->next = head;
        return node;
    }

    place = &head;
    current = *place;
    while (current != NULL && strcmp(current->name, name) < 0) {
        place = &current->next;
        current = *place;
    }
    node->next = *place;
    *place = node;
    return head;
}

//-------------------------------------------------------------------------------------------------
// Function:    free_names
// Description: Free all nodes of a name list and their names.
// Parameter:   struct name_node *head                  first node of the list
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void free_names(struct name_node *head)
{
    struct name_node *next;

    while (head != NULL) {
        next = head->next;
        free(head->name);
        free((char *)head);
        head = next;
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    make_path
// Description: Join a directory name and an entry name with exactly one '/'.
// Parameter:   char *buffer                            receives the path
//              int size                                size of buffer in bytes
//              const char *directory                   directory name
//              const char *name                        entry name
// Return:      int                                     1 if the path fits into buffer, else 0
//-------------------------------------------------------------------------------------------------
static int make_path(char *buffer, int size, const char *directory,
                     const char *name)
{
    int dir_length;
    int name_length;
    int need_slash;

    dir_length = (int)strlen(directory);
    name_length = (int)strlen(name);
    need_slash = (dir_length == 0 || directory[dir_length - 1] != '/') ? 1 : 0;
    if (dir_length + need_slash + name_length >= size)
        return 0;
    if (!need_slash)
        sprintf(buffer, "%s%s", directory, name);
    else
        sprintf(buffer, "%s/%s", directory, name);
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    read_entry_info
// Description: Read metadata for one entry, using the execution directory when execution is set.
// Parameter:   const char *path                        full path to entry
//              int execution                           1 to resolve in execution directory (-x)
//              struct entry_info *out                  receives mode, owner, size and timestamp
// Return:      int                                     0 on success, -1 on error
//-------------------------------------------------------------------------------------------------
static int read_entry_info(const char *path, int execution,
                           struct entry_info *out)
{
    if (!execution) {
        struct stat info;
        struct tm *modified;

        if (stat(path, &info) != 0)
            return -1;
        out->mode = info.st_mode;
        out->uid = info.st_uid;
        out->gid = info.st_gid;
        out->size = info.st_size;
        modified = info.st_mtime == 0 ? NULL : localtime(&info.st_mtime);
        /* The Q9 time library represents an unset date as its
           1999-11-30 epoch; dir prints that value as 00/00/00. */
        if (modified != NULL && modified->tm_year == 99 &&
            modified->tm_mon == 10 && modified->tm_mday == 30)
            modified = NULL;
        if (modified != NULL) {
            out->has_date = 1;
            out->year = modified->tm_year % 100;
            out->month = modified->tm_mon + 1;
            out->day = modified->tm_mday;
            out->hour = modified->tm_hour;
            out->minute = modified->tm_min;
        } else {
            out->has_date = 0;
        }
        return 0;
    } else {
        path_id p;
        fd_stats fd;
        error_code err;
        unsigned long size;
        int month;
        int day;

        err = _os_open(path, FAM_READ | FAM_EXEC, &p);
        if (err != 0)
            err = _os_open(path, FAM_READ | FAM_DIR | FAM_EXEC, &p);
        if (err != 0)
            return -1;
        err = _os_gs_fd(p, sizeof(fd_stats), &fd);
        _os_close(p);
        if (err != 0)
            return -1;
        size = fd._filler_8[1] & 0xff;
        size = (size << 8) | (fd._filler_8[2] & 0xff);
        size = (size << 8) | (fd._filler_8[3] & 0xff);
        size = (size << 8) | (fd._filler_8[4] & 0xff);
        out->mode = (unsigned short)(fd.fd_att & 0xff);
        out->uid = (unsigned int)(fd.fd_own_user & 0xff);
        out->gid = (unsigned int)(fd.fd_own_group & 0xff);
        out->size = size;
        month = fd.fd_date[1] & 0xff;
        day = fd.fd_date[2] & 0xff;
        if (month >= 1 && month <= 12 && day >= 1 && day <= 31) {
            out->has_date = 1;
            out->year = (fd.fd_date[0] & 0xff) % 100;
            out->month = month;
            out->day = day;
            out->hour = fd.fd_date[3] & 0xff;
            out->minute = fd.fd_date[4] & 0xff;
        } else {
            out->has_date = 0;
        }
        return 0;
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    entry_is_directory
// Description: Check whether an entry of a directory is itself a directory.
// Parameter:   const char *directory                   directory name
//              const char *name                        entry name in that directory
//              int execution                           1 to resolve in execution directory (-x)
// Return:      int                                     1 for a directory, else 0
//-------------------------------------------------------------------------------------------------
static int entry_is_directory(const char *directory, const char *name,
                              int execution)
{
    char path[256];
    struct entry_info info;

    if (!make_path(path, sizeof path, directory, name))
        return 0;
    if (read_entry_info(path, execution, &info) != 0)
        return 0;
    /* Q9 keeps the permission bits in the same mode word.  A directory
       therefore has S_IFDIR set in addition to its access attributes; an
       exact masked comparison would reject values such as $00bf. */
    return (info.mode & S_IFDIR) != 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    format_attributes
// Description: Build the attribute string "dsewrewr" from a Q9 mode word;
//              a '-' marks a cleared bit.
// Parameter:   unsigned short mode                     mode word from stat()
//              char *attributes                        receives the string, 9 bytes
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void format_attributes(unsigned short mode, char *attributes)
{
    attributes[0] = (mode & S_IFDIR) ? 'd' : '-';
    attributes[1] = (mode & S_ISHARE) ? 's' : '-';
    attributes[2] = (mode & S_IOEXEC) ? 'e' : '-';
    attributes[3] = (mode & S_IOWRITE) ? 'w' : '-';
    attributes[4] = (mode & S_IOREAD) ? 'r' : '-';
    attributes[5] = (mode & S_IEXEC) ? 'e' : '-';
    attributes[6] = (mode & S_IWRITE) ? 'w' : '-';
    attributes[7] = (mode & S_IREAD) ? 'r' : '-';
    attributes[8] = 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_directory_header
// Description: Print the "Directory of ..." title line with the current time.
// Parameter:   const char *directory                   directory name
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_directory_header(const char *directory)
{
    time_t now;
    struct tm *current;

    now = time((time_t *)0);
    current = localtime(&now);
    if (current == NULL)
        return;
    printf("\015                           Directory of %s %02d:%02d:%02d\015",
           directory, current->tm_hour, current->tm_min, current->tm_sec);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_extended_header
// Description: Print the column titles for the extended listing (-e).
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_extended_header(void)
{
    fputs(" Owner    Modified       Permission Sector     Bytes Name\015",
          stdout);
    fputs("-------   -------------  ---------- ------ --------- ----\015",
          stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_names
// Description: Print the entries of one directory: five per line, one name per
//              line (-u) or with owner, date, attributes and size (-e).
// Parameter:   struct name_node *head                  entries to print
//              const char *directory                   directory the entries belong to
//              const struct list_options *options      command line options
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_names(struct name_node *head, const char *directory,
                        const struct list_options *options)
{
    int column;
    char path[256];
    char display[80];
    char full_name[256];
    char attributes[9];
    struct entry_info info;
    int is_directory;

    column = 0;
    while (head != NULL) {
        is_directory = entry_is_directory(directory, head->name,
                                          options->execution);
        if (options->show_dirs && is_directory)
            sprintf(display, "%s/", head->name);
        else
            strcpy(display, head->name);

        if (options->extended && make_path(path, sizeof path,
          directory, head->name) &&
          read_entry_info(path, options->execution, &info) == 0) {
            format_attributes(info.mode, attributes);
            if (info.has_date) {
                printf("%3u.%-3u %02d/%02d/%02d %02d%02d   ",
                       info.uid, info.gid,
                       info.year, info.month, info.day,
                       info.hour, info.minute);
            } else {
                printf("%3u.%-3u 00/00/00 0000   ",
                       info.uid, info.gid);
            }
            printf("%-8s %6lX %9lu %-s\015", attributes,
                   (unsigned long)head->address, info.size, display);
        } else if (options->unformatted) {
            if (make_path(full_name, sizeof full_name, directory,
                          head->name))
                printf("%s\015", full_name);
            else
                printf("%s\015", display);
        } else if (options->extended) {
            printf("%s\015", display);
        } else {
            printf("%-15s", display);
            ++column;
            if (column == 5) {
                putchar('\015');
                column = 0;
            }
        }
        head = head->next;
    }
    if (!options->unformatted && !options->extended && column != 0)
        putchar('\015');
}

//-------------------------------------------------------------------------------------------------
// Function:    list_directory
// Description: Read and print one directory, then descend into its subdirectories
//              when -r is given, up to the selected depth.
// Parameter:   const char *path                        directory to list
//              const struct list_options *options      command line options
//              int depth                               current recursion depth, 0 at top
// Return:      int                                     0 on success, 1 if it cannot be opened
//-------------------------------------------------------------------------------------------------
static int list_directory(const char *path, const struct list_options *options,
                          int depth)
{
    DIR *directory;
    struct direct *entry;
    struct name_node *names;
    struct name_node *item;
    char child[256];

    if (depth > 32)
        return 1;
    names = NULL;
    if (!options->execution) {
        directory = opendir(path);
        if (directory == NULL) {
            fprintf(stderr, "dir: cannot open %s\015", path);
            return 1;
        }
        while ((entry = readdir(directory)) != NULL) {
            if (!options->all_files && entry->d_name[0] == '.')
                continue;
            if (options->recursive &&
                (strcmp(entry->d_name, ".") == 0 ||
                 strcmp(entry->d_name, "..") == 0))
                continue;
            names = add_name(names, entry->d_name, entry->d_addr,
                             options->sorted);
        }
        closedir(directory);
    } else {
        path_id p;
        unsigned char rec[32];
        char name[29];
        u_int32 count;
        int i;
        long addr;

        if (_os_open(path, FAM_READ | FAM_DIR | FAM_EXEC, &p) != 0) {
            fprintf(stderr, "dir: cannot open %s\015", path);
            return 1;
        }
        for (;;) {
            count = 32;
            if (_os_read(p, (char *)rec, &count) != 0 || count != 32)
                break;
            if (rec[0] == 0)
                continue;
            for (i = 0; i < 28; ++i) {
                unsigned char ch = rec[i];
                name[i] = (char)(ch & 0x7f);
                if (ch & 0x80) {
                    ++i;
                    break;
                }
                if (ch == 0)
                    break;
            }
            name[i] = 0;
            if (!options->all_files && name[0] == '.')
                continue;
            if (options->recursive &&
                (strcmp(name, ".") == 0 || strcmp(name, "..") == 0))
                continue;
            addr = ((long)rec[29] << 16) | ((long)rec[30] << 8) | (long)rec[31];
            names = add_name(names, name, addr, options->sorted);
        }
        _os_close(p);
    }

    if (options->no_descend && options->recursive) {
        printf("%s\015", path);
        free_names(names);
        return 0;
    }

    if (!options->unformatted) {
        print_directory_header(path);
        if (options->extended)
            print_extended_header();
    }
    print_names(names, path, options);

    if (options->recursive && !options->no_descend && depth < options->max_depth) {
        item = names;
        while (item != NULL) {
            if (entry_is_directory(path, item->name, options->execution) &&
                make_path(child, sizeof child, path, item->name))
                list_directory(child, options, depth + 1);
            item = item->next;
        }
    }
    free_names(names);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    strip_line
// Description: Remove trailing CR and LF characters from a line.
// Parameter:   char *line                              line, changed in place
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void strip_line(char *line)
{
    char *end;

    end = line + strlen(line);
    while (end > line && (end[-1] == '\015' || end[-1] == '\012'))
        --end;
    *end = 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and list every directory given on the command line,
//              from a path list (-z) or the current directory.
// Parameter:   int argc                                number of arguments
//              char **argv                             argument strings
// Return:      int                                     0 on success, 1 on any error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct list_options options;
    const char *paths[64];
    int path_count;
    FILE *path_list;
    char line[256];
    int status;			// error code

    options.all_files = 0;
    options.unformatted = 0;
    options.sorted = 1;
    options.extended = 0;
    options.show_dirs = 0;
    options.recursive = 0;
    options.no_descend = 0;
    options.execution = 0;
    options.max_depth = 32;
    path_count = 0;
    path_list = NULL;

    while (--argc > 0) {
        ++argv;
        if ((*argv)[0] == '-') {
            const char *opt = *argv + 1;

            if (*opt == 0) {
                usage();
                return 1;
            }
            while (*opt != 0) {
                char flag = *opt++;

                if (flag == '?') {
                    usage();
                    return 0;
                }
                if (flag == 'a') {
                    options.all_files = 1;
                } else if (flag == 'u') {
                    options.unformatted = 1;
                } else if (flag == 's') {
                    options.sorted = 0;
                } else if (flag == 'e') {
                    options.extended = 1;
                } else if (flag == 'd') {
                    options.show_dirs = 1;
                } else if (flag == 'n') {
                    options.no_descend = 1;
                } else if (flag == 'x') {
                    options.execution = 1;
                } else if (flag == 'r') {
                    options.recursive = 1;
                    if (*opt == '=') {
                        char *end;
                        long value;

                        value = strtol(opt + 1, &end, 10);
                        if (opt[1] == 0 || *end != 0 ||
                            value < 1 || value > 32) {
                            fputs("dir: illegal size for -r option\015", stderr);
                            return 1;
                        }
                        options.max_depth = (int)value;
                        break;
                    }
                } else if (flag == 'z') {
                    if (*opt == '=') {
                        path_list = fopen(opt + 1, "r");
                        if (path_list == NULL)
                            return 1;
                        break;
                    }
                    path_list = stdin;
                } else {
                    usage();
                    return 1;
                }
            }
            continue;
        }
        if (path_count == 64) {
            usage();
            return 1;
        }
        paths[path_count++] = *argv;
    }

    status = 0;
    if (path_list != NULL) {
        while (fgets(line, sizeof line, path_list) != NULL) {
            strip_line(line);
            if (line[0] != 0 && list_directory(line, &options, 0) != 0)
                status = 1;
        }
        if (path_list != stdin)
            fclose(path_list);
    } else {
        int index;

        if (path_count == 0)
            paths[path_count++] = ".";
        for (index = 0; index < path_count; ++index) {
            if (list_directory(paths[index], &options, 0) != 0)
                status = 1;
        }
    }
    return status;
}

#endif /* __Q9_NATIVE64__ */
