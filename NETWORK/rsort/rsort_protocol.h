//-------------------------------------------------------------------------------------------------
// File:        rsort_protocol.h
//
// Description: Program numbers, types and XDR routines of the sort RPC protocol.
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

#ifndef Q9_RSORT_PROTOCOL_H
#define Q9_RSORT_PROTOCOL_H
#include <RPC/rpc.h>
#define SORTPROG 22855
#define SORTVERS 1
#define SORT 1
#define MAXSORTSIZE 64
#define MAXSTRINGLEN 64
typedef char *q9str;
struct q9sortarray { u_int len; q9str *val; };
struct q9sortstrings { struct q9sortarray ss; };

//-------------------------------------------------------------------------------------------------
// Function:    xdr_q9str
// Description: Encode or decode one string of up to MAXSTRINGLEN characters.
// Parameter:   XDR *x                                  XDR stream
//              q9str *p                                string
// Return:      bool_t                                  TRUE on success
//-------------------------------------------------------------------------------------------------
bool_t xdr_q9str(XDR*x,q9str*p){return xdr_string(x,p,MAXSTRINGLEN);}

//-------------------------------------------------------------------------------------------------
// Function:    xdr_q9sortstrings
// Description: Encode or decode an array of up to MAXSORTSIZE strings.
// Parameter:   XDR *x                                  XDR stream
//              struct q9sortstrings *p                 string array
// Return:      bool_t                                  TRUE on success
//-------------------------------------------------------------------------------------------------
bool_t xdr_q9sortstrings(XDR*x,struct q9sortstrings*p){return xdr_array(x,(caddr_t*)&p->ss.val,&p->ss.len,MAXSORTSIZE,sizeof(q9str),xdr_q9str);}

#endif
