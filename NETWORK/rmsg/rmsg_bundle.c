//-------------------------------------------------------------------------------------------------
// File:        rmsg_bundle.c
//
// Description: RPC client: send a message to the message server on a remote host.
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
// 26-11-26| 0.12| Reword delivery message                                                  | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <RPC/rpc.h>
#define MESSAGEPROG 99
#define MESSAGEVERS 1
#define PRINTMESSAGE 1
static struct timeval timeout={25,0};

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Send the message over TCP (program 99, version 1, procedure 1).
// Parameter:   int n                                   number of command line arguments
//              char **v                                command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int n, char **v) { CLIENT*c; int result; char*m;
 if(n>1&&!strcmp(v[1],"-?")){puts("Syntax: rmsg host message");return 0;} if(n!=3){puts("Syntax: rmsg host message");return 1;}
 c=clnt_create(v[1],MESSAGEPROG,MESSAGEVERS,"tcp");if(!c){clnt_pcreateerror(v[1]);return 1;}m=v[2];result=0;
 if(clnt_call(c,PRINTMESSAGE,xdr_wrapstring,&m,xdr_int,&result,timeout)!=RPC_SUCCESS){clnt_perror(c,v[1]);return 1;}puts("Message sent to remote host");return 0; }
