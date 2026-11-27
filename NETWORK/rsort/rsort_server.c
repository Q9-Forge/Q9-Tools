//-------------------------------------------------------------------------------------------------
// File:        rsort_server.c
//
// Description: RPC server: sort the strings sent by rsort clients.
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
// 26-11-26| 0.12| Cast reply pointer to caddr_t for svc_sendreply                          | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rsort_protocol.h"

//-------------------------------------------------------------------------------------------------
// Function:    compare_strings
// Description: qsort comparison of two string pointers.
// Parameter:   const void *a                           pointer to first string
//              const void *b                           pointer to second string
// Return:      int                                     <0, 0 or >0 as strcmp
//-------------------------------------------------------------------------------------------------
static int compare_strings(const void *a, const void *b)
{ return strcmp(*(const char **)a,*(const char **)b); }

//-------------------------------------------------------------------------------------------------
// Function:    sort_dispatch
// Description: Answer NULLPROC, sort a received string array and send it back.
// Parameter:   struct svc_req *request                 RPC request
//              SVCXPRT *transport                      RPC transport
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void sort_dispatch(struct svc_req *request, SVCXPRT *transport)
{
    struct q9sortstrings arguments;
    unsigned int count;
    q9str *values;
    arguments.ss.len=0; arguments.ss.val=0;
    if (!request->rq_proc) { svc_sendreply(transport,xdr_void,0); return; }
    if (request->rq_proc != SORT) { svcerr_noproc(transport); return; }
    if (!svc_getargs(transport,xdr_q9sortstrings,&arguments)) { svcerr_decode(transport); return; }
    count=arguments.ss.len; values=arguments.ss.val;
    if (count > MAXSORTSIZE || (count && !values)) svcerr_decode(transport);
    else {
        qsort(values,count,sizeof(q9str),compare_strings);
        if (!svc_sendreply(transport,xdr_q9sortstrings,(caddr_t)&arguments)) svcerr_systemerr(transport);
    }
    svc_freeargs(transport,xdr_q9sortstrings,&arguments);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Register the sort service over TCP and serve requests.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     1 (svc_run only returns on error)
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    SVCXPRT *transport;
    if (argc != 1) { puts("Syntax: sortd\015Function: sort strings received through RPC"); return argc == 2 && !strcmp(argv[1],"-?") ? 0 : 1; }
    transport=svctcp_create(RPC_ANYSOCK,0,0);
    if (!transport) { fputs("cannot create RPC transport\015",stderr); return 1; }
    pmap_unset(SORTPROG,SORTVERS);
    if (!svc_register(transport,SORTPROG,SORTVERS,sort_dispatch,IPPROTO_TCP)) { fputs("cannot register sorting service\015",stderr); return 1; }
    svc_run(); return 1;
}
