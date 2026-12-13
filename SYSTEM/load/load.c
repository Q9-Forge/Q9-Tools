//-------------------------------------------------------------------------------------------------
// File:        load.c
//
// Description: Load Q9 modules from files into memory, optionally sticky or into colored memory.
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
#include "../../include/q9_error.h"
#include <string.h>
#include <module.h>
#if defined(__Q9_NATIVE64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
#include <modes.h>
#else
#include <errno.h>
#include <memory.h>
#endif

struct options {
    int sticky;
    int print_path;
    int data_dir;
    int ignore;
    u_int32 color;
    const char *data_path;
};

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the command syntax and options.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   load [<opts>] {<module> [<opts>]}\015", stdout);
    fputs("Purpose: load module files into system memory\015", stdout);
    fputs("     -s            mark loaded module as sticky\015", stdout);
    fputs("     -l            show path of each loaded file\015", stdout);
    fputs("     -d            read module file from the default data directory\015", stdout);
#if !defined(__Q9_NATIVE64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
    fputs("     -c=<color>    request a specific memory color\015", stdout);
#endif
    fputs("     -z=<file>     read module file names from <file>\015", stdout);
    fputs("     -i            continue with remaining files after a load error\015", stdout);
    fputs("     -z            read module file names from standard input\015", stdout);
    fputs("     -d=<path>     read module file from directory <path>\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    color_value
// Description: Translate a memory color name into its Q9 memory type.
// Parameter:   const char *name                        color name (PATH, SYSRAM, VIDEO1, VIDEO2)
// Return:      u_int32                                 memory type, (u_int32)-1 if unknown
//-------------------------------------------------------------------------------------------------
#if !defined(__Q9_NATIVE64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
static u_int32 color_value(const char *name)
{
    if (strcmp(name, "PATH") == 0)
        return MEM_ANY;
    if (strcmp(name, "SYSRAM") == 0)
        return SYSRAM;
    if (strcmp(name, "VIDEO1") == 0)
        return VIDEO1;
    if (strcmp(name, "VIDEO2") == 0)
        return VIDEO2;
    return (u_int32)-1;
}
#endif

//-------------------------------------------------------------------------------------------------
// Function:    load_one
// Description: Load one module file with _os_load and report the result.
// Parameter:   const char *name                        module file name
//              struct options *options                 command line options
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int load_one(const char *name, struct options *options)
{
    char path[256];
#if !defined(__Q9_NATIVE64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
    mh_com *header;
    void *data;
    u_int16 type_lang;
    u_int16 attr_rev;
#endif
    error_code error;
    size_t prefix;
    size_t length;

    prefix = options->data_path != NULL ? strlen(options->data_path) : 0;
    length = strlen(name);
    if (length >= sizeof(path) || (options->data_path != NULL && prefix >= sizeof(path)-length-1)) {
        fprintf(stderr, "module file name too long: \"%s\"\015", name);
        return 1;
    }
    if (options->data_path != NULL) {
        memcpy(path, options->data_path, prefix);
        path[prefix++] = '/';
    }
    memcpy(path+prefix, name, length+1);
#if defined(__Q9_NATIVE64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
    error = q9_load_resident(path, (options->data_dir ? FAM_READ : FAM_EXEC) |
                             (options->sticky ? Q9_LOAD_STICKY : 0));
#else
    type_lang = 0;
    attr_rev = 0;
    if (options->sticky)
        attr_rev = (u_int16)(MA_GHOST << 8);
    error = _os_load(path, &header, &data, type_lang, &type_lang,
                     &attr_rev, options->color);
#endif
    if (error != 0) {
        fprintf(stderr, "can't load \"%s\" - Error #" Q9_ERROR_FORMAT "\015", path, Q9_ERROR_ARGS(error));
        return 1;
    }
    if (options->print_path)
        printf("%s\015", path);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and load each named module.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct options options;
    FILE *list;
    char line[256];
    int status;
    int module_count;

    options.sticky = 0;
    options.print_path = 0;
    options.data_dir = 0;
    options.ignore = 0;
#if defined(__Q9_NATIVE64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
    options.color = 0;
#else
    options.color = MEM_ANY;
#endif
    options.data_path = NULL;
    list = NULL;
    status = 0;
    module_count = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) {
            usage();
            return 0;
        } else if (strcmp(*argv, "-s") == 0) {
            options.sticky = 1;
        } else if (strcmp(*argv, "-l") == 0) {
            options.print_path = 1;
        } else if (strcmp(*argv, "-d") == 0) {
            options.data_dir = 1;
#if !defined(__Q9_NATIVE64__) && !defined(__Q9_XTENSA__) && !defined(__Q9_X86__)
            options.data_path = "/dd/CMDS/BOOTOBJS";
#endif
        } else if (strcmp(*argv, "-i") == 0) {
            options.ignore = 1;
        } else if (strcmp(*argv, "-z") == 0) {
            list = stdin;
        } else if (strncmp(*argv, "-z=", 3) == 0) {
            list = fopen(*argv + 3, "r");
            if (list == NULL) {
                fprintf(stderr, "unable to open \"%s\"\015", *argv + 3);
                return 1;
            }
        } else if (strncmp(*argv, "-c=", 3) == 0) {
#if defined(__Q9_NATIVE64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
            fputs("memory colors are not supported on ARM64\015", stderr);
            return 1;
#else
            options.color = color_value(*argv + 3);
            if (options.color == (u_int32)-1) {
                fprintf(stderr, "unrecognized memory color \"%s\"\015", *argv + 3);
                return 1;
            }
#endif
        } else if (strncmp(*argv, "-d=", 3) == 0) {
            options.data_dir = 1;
            options.data_path = *argv + 3;
        } else if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
            return 1;
        } else if (load_one(*argv, &options) != 0) {
            ++module_count;
            status = 1;
            if (!options.ignore)
                return status;
        } else {
            ++module_count;
        }
    }
    if (list != NULL) {
        while (fgets(line, sizeof line, list) != NULL) {
            char *end;
            end = line + strlen(line);
            while (end > line && (end[-1] == '\015' || end[-1] == '\012'))
                --end;
            *end = 0;
            if (*line != 0 && load_one(line, &options) != 0) {
                status = 1;
                if (!options.ignore)
                    break;
            }
        }
        if (list != stdin)
            fclose(list);
    }
    if (list == NULL && module_count == 0) {
        fputs("missing module file names or -z list\015", stderr);
        return 1;
    }
    return status;
}
