//-------------------------------------------------------------------------------------------------
// File:        tcprecv.c
//
// Description: Receive one file over TCP and write it to a local file.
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
static void usage(void){fputs("Syntax: tcprecv file [port]\015Function: receive file over TCP\015     -?        display this help\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Listen on the port (default 20001), accept one connection and write
//              all received data to the file.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){FILE*f;struct sockaddr_in a;int ls,cs,n,port=20001;signed char b[1024];
 if(argc>1&&!strcmp(argv[1],"-?")){usage();return 0;}if(argc<2||argc>3){usage();return 1;}if(argc==3)port=atoi(argv[2]);f=fopen(argv[1],"wb");if(!f){fputs("can't create output\015",stderr);return 1;}memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_port=htons((u_short)port);a.sin_addr.s_addr=INADDR_ANY;ls=socket(AF_INET,SOCK_STREAM,0);if(ls<0){fclose(f);return 1;}if(bind(ls,(struct sockaddr*)&a,sizeof a)<0||listen(ls,1)<0){fputs("listen failed\015",stderr);_os_close(ls);fclose(f);return 1;}cs=accept(ls,(struct sockaddr*)0,(int*)0);if(cs<0){fputs("accept failed\015",stderr);_os_close(ls);fclose(f);return 1;}while((n=recv(cs,(char*)b,sizeof b,0))>0)if(fwrite(b,1,(size_t)n,f)!=(size_t)n){fputs("write failed\015",stderr);_os_close(cs);_os_close(ls);fclose(f);return 1;}_os_close(cs);_os_close(ls);fclose(f);return n<0?1:0;}
