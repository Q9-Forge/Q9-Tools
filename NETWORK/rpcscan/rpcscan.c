//-------------------------------------------------------------------------------------------------
// File:        rpcscan.c
//
// Description: Scan a range of RPC program numbers on the portmapper of a host.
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
#include <stdlib.h>
#include <SPF/BSD/sys/types.h>
#include <SPF/BSD/netinet/in.h>
#include <SPF/BSD/netdb.h>
#include <SPF/RPC/rpc.h>
#include <SPF/RPC/pmap_clnt.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){puts("Syntax: rpcscan host [first-program last-program]\015Function: scan RPC portmapper program range\015");}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Query version 1 of each program in the range (default 100000 to 100020)
//              for tcp and udp and print the registered ports.
// Parameter:   int n                                   number of command line arguments
//              char **v                                command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int n, char **v) {struct sockaddr_in a;struct hostent*h;unsigned long ip,p,first=100000,last=100020,port;char*name;if(n>1&&!strcmp(v[1],"-?")){usage();return 0;}if(n<2||n>4){usage();return 1;}name=v[1];if(n>2)first=atol(v[2]);if(n>3)last=atol(v[3]);memset(&a,0,sizeof a);a.sin_family=AF_INET;h=gethostbyname(name);if(h)memcpy(&a.sin_addr.s_addr,h->h_addr,4);else{ip=inet_addr(name);if(ip==(unsigned long)-1){fputs("unknown host\015",stderr);return 1;}a.sin_addr.s_addr=ip;}printf("RPC programs on %s\015",name);for(p=first;p<=last;p++){port=pmap_getport(&a,p,1,IPPROTO_TCP);if(port)printf("%lu/tcp port %lu\015",p,port);port=pmap_getport(&a,p,1,IPPROTO_UDP);if(port)printf("%lu/udp port %lu\015",p,port);}return 0;}
