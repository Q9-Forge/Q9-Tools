//-------------------------------------------------------------------------------------------------
// File:        proto.c
//
// Description: Resolve a protocol name to its protocol number through NetDB.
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
static void usage(void){fputs("Syntax: proto name\015Function: resolve network protocol\015     -?        display this help\015",stdout);}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Look up the protocol with getprotobyname and print its number.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv){struct protoent*p;if(argc>1&&!strcmp(argv[1],"-?")){usage();return 0;}if(argc!=2){usage();return 1;}p=getprotobyname(argv[1]);if(!p){fputs("protocol not found\015",stderr);return 1;}printf("%s: number %d\015",p->p_name,p->p_proto);return 0;}
