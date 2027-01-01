//-------------------------------------------------------------------------------------------------
// File:        service.c
//
// Description: Resolve a service name and protocol to its port through NetDB.
// Owner:       afoe / cla
// Version:     0.12
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-10| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-12-30| 0.12| Port taken from network byte order                                       | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <SPF/BSD/sys/types.h>
#include <SPF/BSD/netinet/in.h>
#include <SPF/BSD/netdb.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){fputs("Syntax: service name protocol\015Function: resolve network service\015     -?        display this help\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Look up the service with getservbyname and print its port.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){struct servent*s;if(argc>1&&!strcmp(argv[1],"-?")){usage();return 0;}if(argc!=3){usage();return 1;}s=getservbyname(argv[1],argv[2]);if(!s){fputs("service not found\015",stderr);return 1;}printf("%s/%s: port %d\015",s->s_name,s->s_proto,ntohs((u_short)s->s_port));return 0;}
