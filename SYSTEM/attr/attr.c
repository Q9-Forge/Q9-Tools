//-------------------------------------------------------------------------------------------------
// File:        attr.c
//
// Description: Display or change the attributes (permission bits) of files and directories.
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
// 26-12-30| 0.13| Show the flags a volume kept; group flags of the 64-bit systems          | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <modes.h>
#include <UNIX/stat.h>

#ifdef __Q9_NATIVE64__
#define GROUP_SHIFT     4
#define PUBLIC_FLAGS    (S_IOREAD | S_IOWRITE | S_IOEXEC)
#define GROUP_FLAGS     (PUBLIC_FLAGS >> GROUP_SHIFT)
#endif

extern int stat(const char *, struct stat *);
extern int chmod(const char *, int);

struct options {
    int quiet;
    int no_print;
    int execution_dir;
};

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    attr [<opts>] {<path> [<opts>] <permissions>}\015", stdout);
    fputs("Purpose:  show or modify file permission flags\015", stdout);
    fputs("     -z=<path> read path names from <path>\015", stdout);
    fputs("     -z        read path names from standard input\015", stdout);
    fputs("     -x        resolve path in the execution directory\015", stdout);
    fputs("     -q        quiet mode, omit file open errors\015", stdout);
    fputs("     -a        suppress attribute output after modification\015", stdout);
    fputs("     -n        clear the following permission flags\015", stdout);
    fputs("     -         set the following permission flags\015", stdout);
    fputs("Flags:      d s pe pw pr e w r\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_attributes
// Description: Print a path and its attributes in the order d s pe pw pr e w r.
// Parameter:   const char *path                        path shown in front of the attributes
//              unsigned int mode                       st_mode of the file
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_attributes(const char *path, unsigned int mode)
{
    printf("%-24s %c%c%c%c%c%c%c%c\015", path,
           (mode & S_IFDIR) ? 'd' : '-',
           (mode & S_ISHARE) ? 's' : '-',
           (mode & S_IOEXEC) ? 'e' : '-',
           (mode & S_IOWRITE) ? 'w' : '-',
           (mode & S_IOREAD) ? 'r' : '-',
           (mode & S_IEXEC) ? 'e' : '-',
           (mode & S_IWRITE) ? 'w' : '-',
           (mode & S_IREAD) ? 'r' : '-');
}

//-------------------------------------------------------------------------------------------------
// Function:    apply_permissions
// Description: Apply an attribute specification such as "-npwpr" or "-e" to a mode word.
//              "-" turns the following attributes on, "n" turns them off.
// Parameter:   unsigned int *mode                      mode word, changed in place
//              const char *text                        attribute specification
// Return:      int                                     0 on success, 1 on an unknown attribute
//-------------------------------------------------------------------------------------------------
static int apply_permissions(unsigned int *mode, const char *text)
{
    int enable;
    const char *place;

    enable = 1;
    place = text;
    while (*place != 0) {
        if (*place == '-') {
            enable = 1;
        } else if (*place == 'n') {
            enable = 0;
        } else if (*place == 'd') {
            if (enable) *mode |= S_IFDIR; else *mode &= ~S_IFDIR;
        } else if (*place == 's') {
            if (enable) *mode |= S_ISHARE; else *mode &= ~S_ISHARE;
        } else if (*place == 'p' && place[1] == 'e') {
            if (enable) *mode |= S_IOEXEC; else *mode &= ~S_IOEXEC;
            ++place;
        } else if (*place == 'p' && place[1] == 'w') {
            if (enable) *mode |= S_IOWRITE; else *mode &= ~S_IOWRITE;
            ++place;
        } else if (*place == 'p' && place[1] == 'r') {
            if (enable) *mode |= S_IOREAD; else *mode &= ~S_IOREAD;
            ++place;
        } else if (*place == 'e') {
            if (enable) *mode |= S_IEXEC; else *mode &= ~S_IEXEC;
        } else if (*place == 'w') {
            if (enable) *mode |= S_IWRITE; else *mode &= ~S_IWRITE;
        } else if (*place == 'r') {
            if (enable) *mode |= S_IREAD; else *mode &= ~S_IREAD;
        } else {
            return 1;
        }
        ++place;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    process_path
// Description: Change the attributes of one file if a specification is given (chmod), then
//              print them unless -a was given.
// Parameter:   const char *path                        file or directory
//              const char *permissions                 attribute specification or NULL
//              const struct options *options           command line options
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int process_path(const char *path, const char *permissions,
                        const struct options *options)
{
    struct stat info;
    unsigned int mode;

    if (stat(path, &info) != 0) {
        if (!options->quiet)
            fprintf(stderr, "can't open file \"%s\"\015", path);
        return 1;
    }
    mode = info.st_mode;
    if (permissions != NULL) {
        if (apply_permissions(&mode, permissions) != 0) {
            fprintf(stderr, "unknown attribute or option '%s'\015",
                    permissions);
            return 1;
        }
#ifdef __Q9_NATIVE64__
        /* These volumes also have group flags, which are not shown: they follow the public ones. */
        mode = (mode & ~GROUP_FLAGS) | ((mode & PUBLIC_FLAGS) >> GROUP_SHIFT);
#endif
        if (chmod(path, (int)mode) != 0) {
            fprintf(stderr, "failed to update file attributes.\015");
            return 1;
        }
        /* A volume may not store every flag: show what it kept. */
        if (stat(path, &info) == 0) mode = info.st_mode;
    }
    if (!options->no_print)
        print_attributes(path, mode);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    process_list
// Description: Show the attributes of every file named in a list, one path per line.
// Parameter:   FILE *input                             list of path names (-z)
//              const struct options *options           command line options
// Return:      int                                     0 on success, 1 if any path failed
//-------------------------------------------------------------------------------------------------
static int process_list(FILE *input, const struct options *options)
{
    char line[256];
    int status;

    status = 0;
    while (fgets(line, sizeof line, input) != NULL) {
        char *end;
        end = line + strlen(line);
        while (end > line && (end[-1] == '\015' || end[-1] == '\012'))
            --end;
        *end = 0;
        if (*line != 0 && process_path(line, NULL, options) != 0)
            status = 1;
    }
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and process one path or a path list (-z). The first
//              argument after the path that starts with "-" is taken as the attribute
//              specification.
// Parameter:   int argc                                count of command line parameters
//              char **argv                             command line parameters
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct options options;
    FILE *list;
    const char *path;
    const char *permissions;
    int status;

    options.quiet = 0;
    options.no_print = 0;
    options.execution_dir = 0;
    list = NULL;
    path = NULL;
    permissions = NULL;
    status = 0;

    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) {
            usage();
            return 0;
        } else if (strcmp(*argv, "-q") == 0) {
            options.quiet = 1;
        } else if (strcmp(*argv, "-a") == 0) {
            options.no_print = 1;
        } else if (strcmp(*argv, "-x") == 0) {
            options.execution_dir = 1;
        } else if (strcmp(*argv, "-z") == 0) {
            list = stdin;
        } else if (strncmp(*argv, "-z=", 3) == 0) {
            list = fopen(*argv + 3, "r");
            if (list == NULL) {
                fprintf(stderr, "unable to open \"%s\"\015", *argv + 3);
                return 1;
            }
        } else if (**argv == '-' && path != NULL && permissions == NULL) {
            /* Attribute specifications themselves begin with '-'. */
            permissions = *argv;
        } else if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
            return 1;
        } else if (path == NULL) {
            path = *argv;
        } else if (permissions == NULL) {
            permissions = *argv;
        } else {
            fprintf(stderr, "too many arguments\015");
            return 1;
        }
    }

    if (list != NULL)
        status = process_list(list, &options);
    else if (path != NULL)
        status = process_path(path, permissions, &options);
    else {
        fputs("missing target path or -z list\015", stderr);
        status = 1;
    }
    if (list != stdin && list != NULL)
        fclose(list);
    return status;
}
