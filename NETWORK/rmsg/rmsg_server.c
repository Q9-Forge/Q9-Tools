//-------------------------------------------------------------------------------------------------
// File:        rmsg_server.c
//
// Description: RPC server: print messages received from rmsg clients
//              (program 99, version 1, procedure 1).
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
#include <string.h>
#include <RPC/rpc.h>

//-------------------------------------------------------------------------------------------------
// Function:    message_dispatch
// Description: Answer NULLPROC, print a received message and reply 1 if it was
//              printed, 0 otherwise.
// Parameter:   struct svc_req *request                 RPC request
//              SVCXPRT *transport                      RPC transport
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void message_dispatch(struct svc_req *request, SVCXPRT *transport)
{
    char *message = 0;
    int result;
    if (!request->rq_proc) { svc_sendreply(transport,xdr_void,0); return; }
    if (request->rq_proc != 1) { svcerr_noproc(transport); return; }
    if (!svc_getargs(transport,xdr_wrapstring,&message)) { svcerr_decode(transport); return; }
    result = fputs(message,stdout) < 0 ? 0 : 1;
    /* 13 = CR, the Q9 line end */
    if (result && fputc(13,stdout) < 0) result = 0;
    if (!svc_sendreply(transport,xdr_int,(caddr_t)&result)) svcerr_systemerr(transport);
    svc_freeargs(transport,xdr_wrapstring,&message);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Register the message service over TCP and serve requests.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     1 (svc_run only returns on error)
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    SVCXPRT *transport;
    if (argc != 1) { puts("Syntax: msgd\015Function: display messages received through RPC"); return argc == 2 && !strcmp(argv[1],"-?") ? 0 : 1; }
    transport = svctcp_create(RPC_ANYSOCK,0,0);
    if (!transport) { fputs("cannot create RPC transport\015",stderr); return 1; }
    pmap_unset(99,1);
    if (!svc_register(transport,99,1,message_dispatch,IPPROTO_TCP)) { fputs("cannot register message service\015",stderr); return 1; }
    svc_run();
    return 1;
}
