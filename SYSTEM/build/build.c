//-------------------------------------------------------------------------------------------------
// File:        build.c
//
// Description: Copy lines from standard input into a new text file.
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
// 26-11-26| 0.12| Reword usage message                                                     | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){fputs("Usage:   build <path>\015Purpose: create a text file from standard input\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Create the output file and copy standard input into it until EOF.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){FILE *out;char line[256];if(argc==2&&!strcmp(argv[1],"-?")){usage();return 0;}if(argc!=2){fputs("one output path required\015",stderr);return 1;}out=fopen(argv[1],"w");if(!out){fputs("can't create file\015",stderr);return 1;}while(fgets(line,sizeof line,stdin)!=NULL)fputs(line,out);fclose(out);return 0;}
