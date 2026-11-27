//-------------------------------------------------------------------------------------------------
// File:        bootpwait.c
//
// Description: Wait for one BOOTP reply and print the assigned address.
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
#include <SPF/BSD/sys/types.h>
#include <SPF/BSD/sys/socket.h>
#include <SPF/BSD/netinet/in.h>
#include <SPF/BSD/netdb.h>
#include <SPF/BSD/protocols/bootp.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){puts("Syntax: bootpwait [-?]\015Function: wait for one BOOTP reply\015");}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Bind the BOOTP client port, wait up to 10 seconds for one reply and
//              print server, assigned address and boot file.
// Parameter:   int n                                   number of command line arguments
//              char **v                                command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int n, char **v) {int s;struct sockaddr_in a,from;struct bootp p;int flen;struct timeval tv;struct in_addr z;if(n>1&&!strcmp(v[1],"-?")){usage();return 0;}if(n>1){usage();return 1;}s=socket(AF_INET,SOCK_DGRAM,0);if(s<0){fputs("socket failed\015",stderr);return 1;}memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_port=htons(IPPORT_BOOTPC);a.sin_addr.s_addr=INADDR_ANY;if(bind(s,(struct sockaddr*)&a,sizeof a)<0){fputs("bind failed\015",stderr);return 1;}tv.tv_sec=10;tv.tv_usec=0;if(setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,(char*)&tv,sizeof tv)<0)puts("warning: receive timeout unavailable");flen=sizeof from;if(recvfrom(s,(char*)&p,sizeof p,0,(struct sockaddr*)&from,&flen)<0){fputs("no BOOTP reply\015",stderr);return 1;}z=p.bp_yiaddr;printf("BOOTP reply from %s, assigned address %s\015",inet_ntoa(from.sin_addr),inet_ntoa(z));if(p.bp_file[0])printf("boot file: %s\015",p.bp_file);return 0;}
