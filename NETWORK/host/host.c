//-------------------------------------------------------------------------------------------------
// File:        host.c
//
// Description: Resolve a host name to its IP address through the NetDB library.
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
static void usage(void){fputs("Syntax: host name\015Function: resolve hostname\015     -?        display this help\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Look up the host with gethostbyname and print its first address.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){struct hostent*h;if(argc>1&&!strcmp(argv[1],"-?")){usage();return 0;}if(argc!=2){usage();return 1;}h=gethostbyname(argv[1]);if(!h){fprintf(stderr,"unknown host %s\015",argv[1]);return 1;}printf("%s: %s\015",argv[1],inet_ntoa(*(struct in_addr*)h->h_addr));return 0;}
