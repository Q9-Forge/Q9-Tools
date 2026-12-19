//-------------------------------------------------------------------------------------------------
// File:        break.c
//
// Description: Enter the Q9 system level debugger.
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
// 26-11-26| 0.12| Reword usage message                                                     | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include "../../include/q9_error.h"
#include <process.h>

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Call _os_sysdbg to enter the system debugger.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on syntax error or no debugger
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    error_code err;
    if (argc != 1) {
        fputs("Usage:   break\015Purpose: enter the system debugger\015", stdout);
        return 1;
    }
    err = _os_sysdbg((void *)0, (void *)0);
    if (err) {
        Q9_REPORT(err, "system debugger unavailable - ");
        return 1;
    }
    return 0;
}
