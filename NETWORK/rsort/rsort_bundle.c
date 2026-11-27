//-------------------------------------------------------------------------------------------------
// File:        rsort_bundle.c
//
// Description: RPC client: sort strings on a remote host through the sort service.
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
#include <RPC/rpc.h>
#include "rsort_protocol.h"
static struct timeval timeout={25,0};

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Send the strings to the sort service over TCP and print the sorted list.
// Parameter:   int n                                   number of command line arguments
//              char **v                                command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int n, char **v) { CLIENT*c; struct q9sortstrings a,r; int i; q9str *sorted;
 if(n>1&&!strcmp(v[1],"-?")){puts("Syntax: rsort host string ...");return 0;}if(n<3){puts("Syntax: rsort host string ...");return 1;}
 a.ss.len=n-2;a.ss.val=&v[2];r.ss.len=0;r.ss.val=0;c=clnt_create(v[1],SORTPROG,SORTVERS,"tcp");if(!c){clnt_pcreateerror(v[1]);return 1;}
 if(clnt_call(c,SORT,xdr_q9sortstrings,&a,xdr_q9sortstrings,&r,timeout)!=RPC_SUCCESS){clnt_perror(c,v[1]);return 1;}sorted=r.ss.val;for(i=0;i<r.ss.len;i++)puts(sorted[i]);return 0; }
