//-------------------------------------------------------------------------------------------------
// File:        free.c
//
// Description: Report the number of free sectors on an RBF device.
// Owner:       afoe / cla
// Version:     0.14
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-04| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Accept -s option as advertised in usage                                  | gud
// 26-11-26| 0.13| Reword usage and diagnostic messages                                     | gud
// 26-12-02| 0.14| _os9_gs_free as declared in sg_codes.h; a device name that is a directory | cla
//         |     | is opened as one                                                         |
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <modes.h>
#include <sg_codes.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){fputs("Usage:   free [<opts>] {<device>}\015Purpose: show available disk sectors on an RBF device\015     -b[=]size  buffer size in KB (not implemented)\015     -s         (not implemented)\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Open the device and read its free sector count with _os9_gs_free.
//              -b is accepted but has no effect.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){const char *dev=NULL;path_id p;u_int32 free_sectors=0;error_code e;while(--argc>0){++argv;if(!strcmp(*argv,"-?")){usage();return 0;}else if(!strncmp(*argv,"-b",2)||!strcmp(*argv,"-s"))continue;else if(**argv=='-'){fprintf(stderr,"unrecognized option '%c'\015",(*argv)[1]);return 1;}else if(!dev)dev=*argv;else{fputs("too many devices\015",stderr);return 1;}}if(!dev){fputs("missing device name\015",stderr);return 1;}e=_os_open(dev,FAM_READ,&p);if(e)e=_os_open(dev,FAM_READ|FAM_DIR,&p);if(e){fprintf(stderr,"can't open device '%s' - Error #%03d\015",dev,e);return 1;}e=_os9_gs_free(p,&free_sectors);_os_close(p);if(e){fprintf(stderr,"can't get free space - Error #%03d\015",e);return 1;}printf("Free sectors: %lu\015",(unsigned long)free_sectors);return 0;}
