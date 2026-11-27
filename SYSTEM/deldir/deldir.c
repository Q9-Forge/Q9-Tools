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
    fputs("     -z[=]path  read directory names from path or stdin\015", stdout);
    fputs("     -x         resolve relative paths in the execution directory\015", stdout);
    fputs("     -e         overwrite allocated directory sectors\015", stdout);
}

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
    if (error != 0) { fprintf(stderr, "unable to remove directory '%s' - Error #%03d\015", path, error); return 1; }
    printf("Removed directory: %s\015", path);
    return 0;
}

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
    FILE *list=NULL; int execution=0,status=0,names=0;
    while(--argc>0){++argv;if(strcmp(*argv,"-?")==0){usage();return 0;}else if(strcmp(*argv,"-x")==0)execution=1;else if(strcmp(*argv,"-e")==0)continue;else if(strcmp(*argv,"-z")==0)list=stdin;else if(strncmp(*argv,"-z=",3)==0)list=fopen(*argv+3,"r");else if(**argv=='-'){fprintf(stderr,"unrecognized option '%c'\015",(*argv)[1]);return 1;}else{++names;if(delete_one(*argv,execution)!=0)status=1;}}
    if(list!=NULL){char line[256];while(fgets(line,sizeof line,list)!=NULL){char *e=line+strlen(line);while(e>line&&(e[-1]=='\015'||e[-1]=='\012'))--e;*e=0;if(*line!=0){++names;if(delete_one(line,execution)!=0)status=1;}}if(list!=stdin)fclose(list);}
    if(names==0){fputs("missing directory names or -z list\015",stderr);return 1;}return status;
}
