//-------------------------------------------------------------------------------------------------
// File:        route.c
//
// Description: Display the IPv4 route table (read-only).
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
// Function:    show
// Description: Format an IPv4 socket address as dotted decimal, other families as "*".
// Parameter:   struct sockaddr *s                      socket address
//              char *out                               receives the text
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void show(struct sockaddr*s,char*out){struct sockaddr_in*i=(struct sockaddr_in*)s;if(s->sa_family==AF_INET)strcpy(out,inet_ntoa(i->sin_addr));else strcpy(out,"*");}

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){puts("Syntax: route [-n] [-?]\015Function: display the IPv4 route table (read-only)\015     -n        keep numeric addresses (default)\015");}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Print all route table entries returned by getroutent.
// Parameter:   int n                                   number of command line arguments
//              char **v                                command line arguments
// Return:      int                                     0 on success, 1 on syntax error
//-------------------------------------------------------------------------------------------------
int main(int n, char **v) {struct rtreq*r;char d[32],g[32],m[32];while(--n>0){++v;if(!strcmp(*v,"-?")){usage();return 0;}if(!strcmp(*v,"-n"))continue;usage();return 1;}puts("Destination       Gateway           Netmask           Flags");r=getroutent();while(r){show(&r->dst,d);show(&r->gateway,g);show(&r->netmask,m);printf("%-17s %-17s %-17s %04x\015",d,g,m,r->flags);r=getroutent();}endroutent();return 0;}
