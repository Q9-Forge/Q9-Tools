//-------------------------------------------------------------------------------------------------
// File:        rdir_bundle.c
//
// Description: RPC client: list a directory on a remote host through the rdir service.
// Owner:       afoe / cla
// Version:     0.12
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-10| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Reword output header                                                     | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <RPC/rpc.h>
#include <time.h>
#include "rdir_protocol.h"
static struct timeval timeout={25,0};
static struct q9readdir_res q9readdir_result;

//-------------------------------------------------------------------------------------------------
// Function:    q9readdir_1
// Description: Client stub: call the READDIR procedure with one directory name.
// Parameter:   nametype *arg                           directory name
//              CLIENT *c                               RPC client handle
// Return:      struct q9readdir_res *                  result, NULL if the RPC call failed
//-------------------------------------------------------------------------------------------------
struct q9readdir_res *q9readdir_1(nametype *arg,CLIENT*c){bzero(&q9readdir_result,sizeof q9readdir_result);if(clnt_call(c,READDIR,xdr_nametype,arg,xdr_q9result,&q9readdir_result,timeout)!=RPC_SUCCESS)return 0;return &q9readdir_result;}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Connect to the rdir service over TCP and print the remote directory.
// Parameter:   int n                                   number of command line arguments
//              char **v                                command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int n, char **v) { CLIENT*c; struct q9readdir_res*r; char*server; char*dir;
 if(n>1&&!strcmp(v[1],"-?")){puts("Syntax: rdir host directory");return 0;} if(n!=3){puts("Syntax: rdir host directory");return 1;}
 server=v[1];dir=v[2];c=clnt_create(server,DIRPROG,DIRVERS,"tcp");if(!c){clnt_pcreateerror(server);return 1;}
 r=q9readdir_1(&dir,c);if(!r){clnt_perror(c,server);return 1;}if(r->status){printf("remote error %d\015",r->status);return 1;}printf("Entries in %s:%s\015",server,dir);while(r->list){printf("%s\015",r->list->name);r->list=r->list->next;}return 0; }
