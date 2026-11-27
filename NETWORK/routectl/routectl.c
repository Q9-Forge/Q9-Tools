//-------------------------------------------------------------------------------------------------
// File:        routectl.c
//
// Description: Add or delete an IPv4 route; the change needs the --apply option.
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
#include <SPF/BSD/netinet/in.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){puts("Syntax: routectl add|delete destination gateway [netmask]\015Function: controlled route table update\015The update requires the literal --apply option.\015");}

//-------------------------------------------------------------------------------------------------
// Function:    addr
// Description: Fill a socket address with an IPv4 address in dotted decimal text.
// Parameter:   struct sockaddr *s                      receives the address
//              char *text                              IPv4 address text
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void addr(struct sockaddr*s,char*text){struct sockaddr_in*i=(struct sockaddr_in*)s;memset(s,0,sizeof *s);s->sa_len=sizeof(struct sockaddr_in);s->sa_family=AF_INET;i->sin_addr.s_addr=inet_addr(text);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Add or delete one route with putroutent / delroutent. A netmask of "-"
//              stands for 0.0.0.0.
// Parameter:   int n                                   number of command line arguments
//              char **v                                command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int n, char **v) {struct rtreq r;error_code e;if(n>1&&!strcmp(v[1],"-?")){usage();return 0;}if(n<5||n>6){usage();return 1;}if(n!=6||strcmp(v[5],"--apply")){fputs("refusing route change: add --apply\015",stderr);return 1;}memset(&r,0,sizeof r);addr(&r.dst,v[2]);addr(&r.gateway,v[3]);addr(&r.netmask,n==6&&strcmp(v[4],"-")?v[4]:"0.0.0.0");if(!strcmp(v[1],"add")){e=putroutent(&r);}else if(!strcmp(v[1],"delete")){e=delroutent(&r);}else{usage();return 1;}if(e){printf("route operation failed: %d\015",e);return 1;}puts("route operation completed");return 0;}
