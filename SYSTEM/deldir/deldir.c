//-------------------------------------------------------------------------------------------------
// File:        deldir.c
//
// Description: Delete directories given on the command line or read from a file.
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
#include "../../include/q9_error.h"

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    deldir [<opts>] {<dir> [<opts>]}\015", stdout);
    fputs("Purpose:  remove one or more directories\015", stdout);
    fputs("     -z         read directory names from standard input\015", stdout);
    fputs("     -z=file    read directory names from file\015", stdout);
    fputs("     -x         resolve relative paths in the execution directory\015", stdout);
    fputs("     -e         accepted; sector overwrite is unsupported\015", stdout);
#ifdef __Q9_ARM64__
    fputs("Confirms each root with Delete, List, or Quit; deletion includes its contents.\015",stdout);
#endif
}

#ifdef __Q9_ARM64__
#include "deldir_arm64.h"
#else
//-------------------------------------------------------------------------------------------------
// Function:    delete_one
// Description: Delete one directory with _os_delete (FAM_DIR, plus FAM_EXEC for -x).
// Parameter:   const char *path                        directory path
//              int execution                           1: path is relative to the execution dir
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int delete_one(const char *path, int execution)
{
    error_code error = _os_delete(path, FAM_DIR | (execution ? FAM_EXEC : 0));
    if (error != 0) { fprintf(stderr, "unable to remove directory '%s' - Error #" Q9_ERROR_FORMAT "\015", path, Q9_ERROR_ARGS(error)); return 1; }
    printf("Removed directory: %s\015", path);
    return 0;
}

#endif

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Delete all named directories; -z reads names from stdin, -z=file from a
//              file. -e is accepted but has no effect.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 if all directories were deleted, 1 otherwise
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    FILE *list=NULL; int execution=0,status=0,names=0,i;
    for (i=1;i<argc;i++) {
        const char *arg=argv[i];
        if (!strcmp(arg,"-?")) { usage(); return 0; }
        else if (!strcmp(arg,"-x")) execution=1;
        else if (!strcmp(arg,"-e")) continue;
        else if (!strcmp(arg,"-z")) { if (list && list!=stdin) fclose(list); list=stdin; }
        else if (!strncmp(arg,"-z=",3)) {
            if (list && list!=stdin) fclose(list);
            list=fopen(arg+3,"r");
            if (!list) { fprintf(stderr,"unable to open \"%s\"\015",arg+3); return 1; }
        } else if (*arg=='-') { fprintf(stderr,"unrecognized option '%c'\015",arg[1]); return 1; }
        else {
            names++; if (delete_one(arg,execution)) status=1;
#ifdef __Q9_ARM64__
            if (deldir_quit) { if (list && list!=stdin) fclose(list); return status; }
#endif
        }
    }
    if (list) {
        char line[256];
        while (fgets(line,sizeof(line),list)) {
            size_t length=strlen(line);
            char *end=line+length;
            if (length==sizeof(line)-1 && line[length-1]!='\015' && line[length-1]!='\012') {
                fputs("directory list name too long\015",stderr); status=1; break;
            }
            while (end>line && (end[-1]=='\015' || end[-1]=='\012')) *--end=0;
            if (!*line) continue;
            names++; if (delete_one(line,execution)) status=1;
#ifdef __Q9_ARM64__
            if (deldir_quit) break;
#endif
        }
        if (ferror(list)) { fputs("unable to read directory list\015",stderr); status=1; }
        if (list!=stdin) fclose(list);
    }
    if (!names && !status) { fputs("missing directory names or -z list\015",stderr); return 1; }
    return status;
}
