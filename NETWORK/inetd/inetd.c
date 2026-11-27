//-------------------------------------------------------------------------------------------------
// File:        inetd.c
//
// Description: Print the NetDB inetd service entries.
// Owner:       afoe / cla
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-10| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <SPF/BSD/netdb.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){puts("Syntax: inetd [-?]\015Function: display NetDB inetd service entries\015");}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Print service, protocol, socket type and wait status of each entry.
// Parameter:   int n                                   number of command line arguments
//              char **v                                command line arguments
// Return:      int                                     0 on success, 1 on syntax error
//-------------------------------------------------------------------------------------------------
int main(int n, char **v) {struct inetdent*e;if(n>1&&!strcmp(v[1],"-?")){usage();return 0;}if(n>1){usage();return 1;}e=getinetdent();while(e){printf("%s %s type=%d wait=%d\015",e->service_name?e->service_name:"",e->protocol?e->protocol:"",e->socket_type,e->wait_status);e=getinetdent();}return 0;}
