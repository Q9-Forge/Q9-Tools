//-------------------------------------------------------------------------------------------------
// File:        rdir_server.c
//
// Description: RPC server (dird) that returns the entry names of a directory to rdir clients;
//              the XDR definitions are shared with the client in rdir_protocol.h.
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
#include <dir.h>
#include <errno.h>
#include "rdir_protocol.h"

//-------------------------------------------------------------------------------------------------
// Function:    release_names
// Description: Free a list of names built by directory_dispatch.
// Parameter:   namelist list                           first node of the list
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void release_names(namelist list)
{
    namelist next;
    while (list) { next=list->next; free(list->name); free((char *)list); list=next; }
}

//-------------------------------------------------------------------------------------------------
// Function:    directory_dispatch
// Description: Handle one RPC request: NULLPROC gets an empty reply, READDIR gets the entry
//              names of the directory passed as argument (status = errno on failure).
// Parameter:   struct svc_req *request                 RPC request
//              SVCXPRT *transport                      RPC transport of the request
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void directory_dispatch(struct svc_req *request, SVCXPRT *transport)
{
    nametype path=0;
    struct q9readdir_res result;
    DIR *directory;
    struct direct *entry;
    namelist node, tail=0;
    result.status=0; result.list=0;
    if (!request->rq_proc) { svc_sendreply(transport,xdr_void,0); return; }
    if (request->rq_proc != READDIR) { svcerr_noproc(transport); return; }
    if (!svc_getargs(transport,xdr_nametype,&path)) { svcerr_decode(transport); return; }
    directory=opendir(path);
    if (!directory) result.status=errno ? errno : 1;
    else {
        while ((entry=readdir(directory)) != 0) {
            node=(namelist)malloc(sizeof(struct q9namenode));
            if (!node) { result.status=1; break; }
            node->name=malloc(strlen(entry->d_name)+1); node->next=0;
            if (!node->name) { free((char *)node); result.status=1; break; }
            strcpy(node->name,entry->d_name);
            if (tail) tail->next=node;
            else result.list=node;
            tail=node;
        }
        closedir(directory);
    }
    if (!svc_sendreply(transport,xdr_q9result,(caddr_t)&result)) svcerr_systemerr(transport);
    release_names(result.list);
    svc_freeargs(transport,xdr_nametype,&path);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Register the directory service (TCP) with the portmapper and serve requests
//              until svc_run returns.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 for -?, otherwise 1 (error or end)
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    SVCXPRT *transport;
    if (argc != 1) { puts("Syntax: dird\015Function: report directories through RPC"); return argc == 2 && !strcmp(argv[1],"-?") ? 0 : 1; }
    transport=svctcp_create(RPC_ANYSOCK,0,0);
    if (!transport) { fputs("cannot create RPC transport\015",stderr); return 1; }
    pmap_unset(DIRPROG,DIRVERS);
    if (!svc_register(transport,DIRPROG,DIRVERS,directory_dispatch,IPPROTO_TCP)) { fputs("cannot register directory service\015",stderr); return 1; }
    svc_run(); return 1;
}
