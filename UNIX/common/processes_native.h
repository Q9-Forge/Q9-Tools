//-------------------------------------------------------------------------------------------------
// File:        processes_native.h
//
// Description: Process list for the 64-bit systems: the kernel reports for ps and who, with the
//              terminal of each process taken from the path reports.
// Owner:       afoe / cla
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-30| 0.10| Initial version                                                          | cla
//---------+-----+--------------------------------------------------------------------------+------

#ifndef Q9_PROCESSES_NATIVE_H
#define Q9_PROCESSES_NATIVE_H

#include "unix.h"
#include <time.h>
#include <process.h>
#include "abi.h"
#include "native_call.h"

extern int q9_path_report(u_int32 path, struct q9a_path_info *record, u_int32 kind, u_int32 after);

#define N_MAX_PROCESSES 256     // processes handled at most
#define N_CLOCK_SET     1577836800  // 2020: an earlier time means that the clock is not set
#define N_TICKS         100U    // clock ticks per second in the process report

struct n_process {
    struct q9_process_snapshot info;
    unsigned int group;
    unsigned int user;
    time_t start;               // 0 while the clock is not set
    char tty[33];               // device of the standard input, "?" if it is no terminal
};

static struct n_process n_list[N_MAX_PROCESSES];
static u_int32 n_ids[N_MAX_PROCESSES + 1];      // number of processes, then their IDs

//-------------------------------------------------------------------------------------------------
// Function:    n_terminals
// Description: Enter the terminal of every process: the owners of a terminal path that use it as
//              path 0.
// Parameter:   int count                               processes in n_list
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void n_terminals(int count)
{
    struct q9a_path_info path;
    int cursor = 0;
    int index;
    u_int32 after;

    while ((cursor = q9_path_report((u_int32)cursor, &path, Q9A_PATH_NEXT, 0)) > 0) {
        after = 0;
        while (q9_path_report((u_int32)cursor, &path, Q9A_PATH_DETAIL, after) > 0) {
            if (path.scf && (path.locals & 1U))
                for (index = 0; index < count; ++index)
                    if (n_list[index].info.p_id == path.pid) strcpy(n_list[index].tty, path.device);
            if (path.pid <= after) break;
            after = path.pid;
        }
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    n_read
// Description: Read all processes. One that ends meanwhile is left out.
// Parameter:   void                                    no parameter
// Return:      int                                     number of processes in n_list, -1 on error
//-------------------------------------------------------------------------------------------------
static int n_read(void)
{
    u_int32 size = sizeof n_ids;
    time_t now = time(NULL);
    u_int32 index;
    int count = 0;

    if (_os_get_prtbl(n_ids, &size) != 0) return -1;
    for (index = 0; index < n_ids[0] && count < N_MAX_PROCESSES; ++index) {
        struct n_process *p = n_list + count;
        size = sizeof p->info;
        if (_os_gprdsc(n_ids[index + 1], &p->info, &size) != 0) continue;
        p->group = p->info.p_owner >> 16;
        p->user = p->info.p_owner & 0xffffU;
        p->start = now > N_CLOCK_SET ? now - (time_t)(p->info.p_age_ticks / N_TICKS) : 0;
        strcpy(p->tty, "?");
        ++count;
    }
    n_terminals(count);
    return count;
}

//-------------------------------------------------------------------------------------------------
// Function:    n_self
// Description: Find the calling process.
// Parameter:   int count                               processes in n_list
// Return:      struct n_process *                      entry of the caller, NULL if missing
//-------------------------------------------------------------------------------------------------
static struct n_process *n_self(int count)
{
    struct q9a_identity id;
    int index;

    if (q9_native_call(Q9A_ID, (uintptr_t)&id, 0, 0, 0).value < 0) return NULL;
    for (index = 0; index < count; ++index)
        if (n_list[index].info.p_id == id.pid) return n_list + index;
    return NULL;
}
#endif
