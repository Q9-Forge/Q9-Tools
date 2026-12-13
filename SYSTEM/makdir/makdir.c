//-------------------------------------------------------------------------------------------------
// File:        makdir.c
//
// Description: Create directories, optionally including all missing parent directories.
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
#include <stdlib.h>
#include <string.h>
#include <modes.h>
#include <UNIX/stat.h>

extern int makdir(const char *, int, int, int);
extern int stat(const char *, struct stat *);

struct options {
    int quiet;
    int parents;
    int execution_dir;
};

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the command syntax and options.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    makdir [<opts>] {<dir name> [<opts>]}\015", stdout);
    fputs("Purpose:  create one or more directories\015", stdout);
    fputs("     -z=<file>   read directory names from <file>\015", stdout);
    fputs("     -z          read directory names from standard input\015", stdout);
    fputs("     -x          create relative paths in the execution directory\015", stdout);
    fputs("     -p          create missing parent directories along the path\015", stdout);
    fputs("     -q          suppress error messages\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    make_one
// Description: Create one directory; an existing directory counts as success.
// Parameter:   const char *path                        directory name
//              const struct options *options           command line options
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int make_one(const char *path, const struct options *options)
{
    struct stat info;

#if defined(__Q9_NATIVE64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
    if (q9_stat_mode(path,options->execution_dir?FAM_EXEC:0,&info)==0) {
#else
    if (stat(path, &info) == 0) {
#endif
        if ((info.st_mode & S_IFDIR) != 0)
            return 0;
        if (!options->quiet)
            fprintf(stderr, "file already exists \"%s\"\015", path);
        return 1;
    }
    if (makdir(path,FAM_WRITE | (options->execution_dir ? FAM_EXEC : 0),
               S_IREAD | S_IWRITE | S_IEXEC |
               S_IOREAD | S_IOWRITE | S_IOEXEC,0) != 0) {
        if (!options->quiet)
            fprintf(stderr, "can't create directory \"%s\"\015", path);
        return 1;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    make_parents
// Description: Create a directory and every missing directory along its path.
// Parameter:   const char *path                        directory name
//              const struct options *options           command line options
// Return:      int                                     0 on success, 1 if a step failed
//-------------------------------------------------------------------------------------------------
static int make_parents(const char *path, const struct options *options)
{
    char buffer[256];
    char *place;
    int status;

    if (strlen(path) >= sizeof buffer)
        return make_one(path, options);
    strcpy(buffer, path);
    status = 0;
    place = buffer;
    while ((place = strchr(place + 1, '/')) != NULL) {
        *place = 0;
        if (*buffer != 0 && make_one(buffer, options) != 0)
            status = 1;
        *place = '/';
    }
    if (make_one(buffer, options) != 0)
        status = 1;
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    process_list
// Description: Create every directory named in a list.
// Parameter:   FILE *input                             open list, one name per line
//              const struct options *options           command line options
// Return:      int                                     0 on success, 1 if a name failed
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
        if (*line != 0 && (options->parents ? make_parents(line, options) :
                           make_one(line, options)) != 0)
            status = 1;
    }
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and create the named directories.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct options options;
    FILE *list;
    int status;
    int names;

    options.quiet = 0;
    options.parents = 0;
    options.execution_dir = 0;
    list = NULL;
    status = 0;
    names = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) {
            usage();
            return 0;
        } else if (strcmp(*argv, "-q") == 0) {
            options.quiet = 1;
        } else if (strcmp(*argv, "-p") == 0) {
            options.parents = 1;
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
        } else if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
            return 1;
        } else {
            ++names;
            if (options.parents) {
                if (make_parents(*argv, &options) != 0) status = 1;
            } else if (make_one(*argv, &options) != 0) {
                status = 1;
            }
        }
    }
    if (list != NULL)
        status |= process_list(list, &options);
    if (list == NULL && names == 0) {
        fputs("missing directory names or -z list\015", stderr);
        status = 1;
    }
    if (list != NULL && list != stdin)
        fclose(list);
    return status;
}
