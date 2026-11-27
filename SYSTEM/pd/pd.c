//-------------------------------------------------------------------------------------------------
// File:        pd.c
//
// Description: Print the device names of the current paths.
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
#include <sg_codes.h>
extern int _gs_devn(int, char *);

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){fputs("Usage:    pd [<opt>]\015Purpose:  show device names of active paths\015     -a        show all active directory paths\015     -x        show the execution directory path\015     -d        show the current data directory path\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: -x prints the device of path 2; otherwise the devices of paths 0 to 3
//              are listed (read with _gs_devn).
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){int all=0,exec=0,data=1,i;char name[128];while(--argc>0){++argv;if(!strcmp(*argv,"-?")){usage();return 0;}else if(!strcmp(*argv,"-a"))all=1;else if(!strcmp(*argv,"-x"))exec=1;else if(!strcmp(*argv,"-d"))data=1;else if(**argv=='-'){fprintf(stderr,"unrecognized option '%c'\015",(*argv)[1]);return 1;}else{fputs("unknown parameter\015",stderr);return 1;}}if(exec){if(_gs_devn(2,name)==0)printf("Execution: %s\015",name);else fputs("can't get execution path\015",stderr);return 0;}if(all||data){for(i=0;i<4;++i)if(_gs_devn(i,name)==0)printf("Path %d: %s\015",i,name);}return 0;}
