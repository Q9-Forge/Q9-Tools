//-------------------------------------------------------------------------------------------------
// File:        rdir_protocol.h
//
// Description: Program numbers, types and XDR routines of the rdir RPC protocol.
// Owner:       afoe / cla
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-11-17| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
//---------+-----+--------------------------------------------------------------------------+------

#ifndef Q9_RDIR_PROTOCOL_H
#define Q9_RDIR_PROTOCOL_H
#include <RPC/rpc.h>
#define MAXNAMELEN 255
typedef char *nametype;
struct q9namenode;
typedef struct q9namenode *namelist;
struct q9namenode { nametype name; namelist next; };
struct q9readdir_res { int status; namelist list; };
bool_t xdr_namelist(XDR*,namelist*);
#define DIRPROG 76
#define DIRVERS 1
#define READDIR 1

//-------------------------------------------------------------------------------------------------
// Function:    xdr_nametype
// Description: Encode or decode one name of up to MAXNAMELEN characters.
// Parameter:   XDR *x                                  XDR stream
//              nametype *p                             name
// Return:      bool_t                                  TRUE on success
//-------------------------------------------------------------------------------------------------
bool_t xdr_nametype(XDR*x,nametype*p){return xdr_string(x,p,MAXNAMELEN);}

//-------------------------------------------------------------------------------------------------
// Function:    xdr_q9namenode
// Description: Encode or decode one list node: name and next pointer.
// Parameter:   XDR *x                                  XDR stream
//              struct q9namenode *p                    list node
// Return:      bool_t                                  TRUE on success
//-------------------------------------------------------------------------------------------------
bool_t xdr_q9namenode(XDR*x,struct q9namenode*p){return xdr_nametype(x,&p->name)&&xdr_namelist(x,&p->next);}

//-------------------------------------------------------------------------------------------------
// Function:    xdr_namelist
// Description: Encode or decode a linked list of names (NULL terminated).
// Parameter:   XDR *x                                  XDR stream
//              namelist *p                             list head
// Return:      bool_t                                  TRUE on success
//-------------------------------------------------------------------------------------------------
bool_t xdr_namelist(XDR*x,namelist*p){return xdr_pointer(x,(char**)p,sizeof(struct q9namenode),xdr_q9namenode);}

//-------------------------------------------------------------------------------------------------
// Function:    xdr_q9result
// Description: Encode or decode the READDIR result; the list is present only if
//              status is 0.
// Parameter:   XDR *x                                  XDR stream
//              struct q9readdir_res *p                 result
// Return:      bool_t                                  TRUE on success
//-------------------------------------------------------------------------------------------------
bool_t xdr_q9result(XDR*x,struct q9readdir_res*p){if(!xdr_int(x,&p->status))return FALSE;if(p->status==0)return xdr_namelist(x,&p->list);return TRUE;}

#endif
