//-------------------------------------------------------------------------------------------------
// File:        del.c
//
// Description: Delete files given on the command line or read as a list of names.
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
#include <modes.h>

extern int unlinkx(const char *, int);

// Command line options, 1 = set. force (-f) and erase (-e) are accepted but not evaluated yet.
struct options { int force; int prompt; int quiet; int execution_dir; int erase; };

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    del [<opts>] {<file> [<opts>]}\015", stdout);
    fputs("Purpose:  remove one or more files\015", stdout);
    fputs("     -z=<path> read file names from <path>\015", stdout);
    fputs("     -z        read file names from standard input\015", stdout);
    fputs("     -x        resolve relative paths in the execution directory\015", stdout);
    fputs("     -f        remove files even without write access\015", stdout);
    fputs("     -p        confirm each file before removal\015", stdout);
    fputs("     -e        overwrite allocated disk sectors\015", stdout);
    fputs("     -q        omit error messages for missing files\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    delete_one
// Description: Delete one file, optionally after asking the user for confirmation.
// Parameter:   const char *path                        name of the file
//              const struct options *options           command line options
// Return:      int                                     0 if deleted or skipped, 1 on error
//-------------------------------------------------------------------------------------------------
static int delete_one(const char *path, const struct options *options)
{
    char answer[8];
    int mode;

    /* Only y/Y confirms; every other answer (also a and q) skips the file. */
    if (options->prompt) {
        printf("Remove '%s' [y/n]? ", path);
        if (fgets(answer, sizeof answer, stdin) == NULL ||
            (answer[0] != 'y' && answer[0] != 'Y'))
            return 0;
    }
    /* FAM_EXEC: resolve a relative name in the execution directory (-x). */
    mode = options->execution_dir ? FAM_EXEC : 0;
    if (unlinkx(path, mode) != 0) {
        if (!options->quiet)
            fprintf(stderr, "unable to delete '%s'\015", path);
        return 1;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    delete_list
// Description: Delete every file named in a list, one name per line.
// Parameter:   FILE *input                             open list of file names
//              const struct options *options           command line options
// Return:      int                                     0 if all were deleted, 1 if one failed
//-------------------------------------------------------------------------------------------------
static int delete_list(FILE *input, const struct options *options)
{
    char line[256];
    int status;

    status = 0;
    while (fgets(line, sizeof line, input) != NULL) {
        char *end;
        end = line + strlen(line);
        while (end > line && (end[-1] == '\015' || end[-1] == '\012')) --end;
        *end = 0;
        if (*line != 0 && delete_one(line, options) != 0) status = 1;
    }
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and delete the given files.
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

    options.force = 0; options.prompt = 0; options.quiet = 0; options.execution_dir = 0;
    options.erase = 0;
    list = NULL;
    status = 0;
    names = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) { usage(); return 0; }
        else if (strcmp(*argv, "-f") == 0) options.force = 1;
        else if (strcmp(*argv, "-p") == 0) options.prompt = 1;
        else if (strcmp(*argv, "-q") == 0) options.quiet = 1;
        else if (strcmp(*argv, "-x") == 0) options.execution_dir = 1;
        else if (strcmp(*argv, "-e") == 0) options.erase = 1;
        else if (strcmp(*argv, "-z") == 0) list = stdin;
        else if (strncmp(*argv, "-z=", 3) == 0) {
            list = fopen(*argv + 3, "r");
            if (list == NULL) { fprintf(stderr, "unable to open '%s'\015", *argv + 3); return 1; }
        } else if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1;
        } else {
            ++names;
            if (delete_one(*argv, &options) != 0) status = 1;
        }
    }
    if (list != NULL) status |= delete_list(list, &options);
    if (list == NULL && names == 0) { fputs("missing file names or -z list\015", stderr); status = 1; }
    if (list != NULL && list != stdin) fclose(list);
    return status;
}
