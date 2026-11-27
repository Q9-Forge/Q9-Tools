//-------------------------------------------------------------------------------------------------
// File:        tcpsend.c
//
// Description: Send one file over a TCP connection.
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
static void usage(void){fputs("Syntax: tcpsend host file [port]\015Function: send file over TCP\015     -?        display this help\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Connect to host and port (default 20001) and send the whole file.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){FILE*f;struct hostent*h;struct sockaddr_in a;unsigned char b[1024];int s,n,port=20001;unsigned long ip;
 if(argc>1&&!strcmp(argv[1],"-?")){usage();return 0;} if(argc<3||argc>4){usage();return 1;} if(argc==4)port=atoi(argv[3]); f=fopen(argv[2],"rb");if(!f){fputs("can't open input\015",stderr);return 1;} memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_port=htons((u_short)port);h=gethostbyname(argv[1]);if(h)memcpy(&a.sin_addr.s_addr,h->h_addr,4);else{ip=inet_addr(argv[1]);if(ip==(unsigned long)-1){fputs("unknown host\015",stderr);fclose(f);return 1;}a.sin_addr.s_addr=ip;} s=socket(AF_INET,SOCK_STREAM,0);if(s<0){fclose(f);return 1;}if(connect(s,(struct sockaddr*)&a,sizeof a)<0){fputs("connect failed\015",stderr);_os_close(s);fclose(f);return 1;}while((n=(int)fread(b,1,sizeof b,f))>0){int sent=0;while(sent<n){int k=send(s,(char*)b+sent,n-sent,0);if(k<=0){fputs("send failed\015",stderr);_os_close(s);fclose(f);return 1;}sent+=k;}}_os_close(s);fclose(f);return 0;}
