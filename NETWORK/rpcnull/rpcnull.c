//-------------------------------------------------------------------------------------------------
// File:        rpcnull.c
//
// Description: Call the NULL procedure of an RPC program to check that it answers.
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
#include <SPF/RPC/rpc.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){fputs("Syntax: rpcnull host program version [tcp|udp]\015Function: call RPC NULLPROC\015     -?        display this help\015",stdout);}
static struct timeval timeout = { 10, 0 };

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Call NULLPROC of program/version on the host over tcp (default) or udp.
// Parameter:   int n                                   number of command line arguments
//              char **v                                command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int n, char **v) {
 CLIENT *c; enum clnt_stat s; char *proto = "tcp";
 if (n > 1 && !strcmp(v[1], "-?")) { usage(); return 0; }
 if (n < 4 || n > 5) { usage(); return 1; }
 if (n == 5) proto = v[4];
 c = clnt_create(v[1], (u_long)atoi(v[2]), (u_long)atoi(v[3]), proto);
 if (!c) { clnt_pcreateerror(v[1]); return 1; }
 s = clnt_call(c, NULLPROC, xdr_void, (caddr_t)0, xdr_void, (caddr_t)0, timeout);
 if (s != RPC_SUCCESS) { clnt_perror(c, "NULLPROC"); return 1; }
 puts("RPC NULLPROC succeeded"); return 0;
}
