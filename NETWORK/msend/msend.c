//-------------------------------------------------------------------------------------------------
// File:        msend.c
//
// Description: Send one message to a UDP multicast group.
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
#include <stdlib.h>
#include <string.h>
#include <modes.h>
#include <SPF/BSD/sys/types.h>
#include <SPF/BSD/sys/socket.h>
#include <SPF/BSD/netinet/in.h>
#include <SPF/BSD/netdb.h>
extern int getstat(int,int,void*); extern int setstat(int,int,void*);

//-------------------------------------------------------------------------------------------------
// Function:    _os_getstat, _os_setstat
// Description: Provide _os_getstat and _os_setstat for the socket library by forwarding
//              to the getstat and setstat C library functions (both on one line).
// Parameter:   int p                                   path number
//              unsigned long c                         status code
//              void *b                                 status data buffer
// Return:      int                                     0 on success, -1 on error
//-------------------------------------------------------------------------------------------------
int _os_getstat(int p,unsigned long c,void*b){return getstat(p,(int)c,b);} int _os_setstat(int p,unsigned long c,void*b){return setstat(p,(int)c,b);}

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){fputs("Syntax: msend group message [port]\015Function: send multicast message\015     -?        display this help\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Send the message as one datagram to group and port (default 20002).
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){struct sockaddr_in a;int s,port=20002;unsigned long ip;const char *msg;
 if(argc>1&&!strcmp(argv[1],"-?")){usage();return 0;}if(argc<3||argc>4){usage();return 1;}if(argc==4)port=atoi(argv[3]);ip=inet_addr(argv[1]);if(ip==(unsigned long)-1){fputs("invalid multicast address\015",stderr);return 1;}memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_addr.s_addr=ip;a.sin_port=htons((u_short)port);msg=argv[2];s=socket(AF_INET,SOCK_DGRAM,0);if(s<0)return 1;if(sendto(s,(char*)msg,strlen(msg),0,(struct sockaddr*)&a,sizeof a)<0){fputs("multicast send failed\015",stderr);_os_close(s);return 1;}_os_close(s);return 0;}
