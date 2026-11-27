//-------------------------------------------------------------------------------------------------
// File:        help.c
//
// Description: Print help files to standard output.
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

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){fputs("Usage:   help [<file>] {[<file>]}\015Purpose: print help files to standard output\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    one
// Description: Copy one file to standard output.
// Parameter:   const char *path                        path of the help file
// Return:      int                                     0 on success, 1 if it can't be opened
//-------------------------------------------------------------------------------------------------
static int one(const char *path){FILE *f=fopen(path,"r");char b[512];int n;if(!f){fprintf(stderr,"unable to open '%s'\015",path);return 1;}while((n=fread(b,1,sizeof b,f))>0)fwrite(b,1,n,stdout);fclose(f);return 0;}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Print every file named on the command line.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 if all files were printed, 1 otherwise
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){int status=0,n=0;while(--argc>0){++argv;if(!strcmp(*argv,"-?")||!strcmp(*argv,"-h")){usage();return 0;}if(**argv=='-'){fprintf(stderr,"unrecognized option '%c'\015",(*argv)[1]);return 1;}++n;if(one(*argv))status=1;}if(!n){fputs("missing help file names\015",stderr);return 1;}return status;}
