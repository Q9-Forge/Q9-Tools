//-------------------------------------------------------------------------------------------------
// File:        events.c
//
// Description: Delete a named system event; listing the event table is not available.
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
#include <events.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){fputs("Usage:   events [<opts>]\015Purpose: inspect or delete system events\015     -h            format event values in hexadecimal\015     -k[=]name     remove named event\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Delete the event named with -k via _os_ev_delete; without -k print a note
//              that the event table cannot be listed.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){const char *kill=NULL;int hex=0;while(--argc>0){++argv;if(!strcmp(*argv,"-?")){usage();return 0;}else if(!strcmp(*argv,"-h"))hex=1;else if(!strncmp(*argv,"-k=",3))kill=*argv+3;else if(!strcmp(*argv,"-k")&&argc>0){kill=*(++argv);--argc;}else{fprintf(stderr,"unrecognized option '%s'\015",*argv);return 1;}}if(kill){error_code e=_os_ev_delete(kill);if(e){fprintf(stderr,"can't delete event '%s' - Error #%03d\015",kill,e);return 1;}return 0;}fputs("Event table enumeration requires the Q9 event-table query service.\015",stdout);if(hex)fputs("Values: hexadecimal mode requested.\015",stdout);return 0;}
