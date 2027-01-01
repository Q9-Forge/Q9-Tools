//-------------------------------------------------------------------------------------------------
// File:        q9_line_ends.h
//
// Description: Line ends of text shown on a Q9 terminal. A Q9 line ends with CR and the terminal
//              adds the line feed. Text from other systems ends lines with LF or CR LF.
// Owner:       afoe / cla
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-30| 0.10| Initial version, from cat                                                | cla
//---------+-----+--------------------------------------------------------------------------+------
#ifndef Q9_LINE_ENDS_H
#define Q9_LINE_ENDS_H

#include <stddef.h>
#include <modes.h>
#include "q9_tool_abi.h"
#if !Q9_TOOL_RUNTIME
extern int _os_getstat(int, int, char *);
#endif

//-------------------------------------------------------------------------------------------------
// Function:    q9_stdout_is_terminal
// Description: Check if standard output is an SCF path.
// Parameter:   void                                    no parameter
// Return:      int                                     1 for a terminal, 0 for a file or pipe
//-------------------------------------------------------------------------------------------------
static int q9_stdout_is_terminal(void)
{
#if Q9_TOOL_RUNTIME
    return isatty(1);
#else
    char options[128];
    return _os_getstat(1, 0, options) == 0 && options[0] == 0;
#endif
}

//-------------------------------------------------------------------------------------------------
// Function:    q9_terminal_lines
// Description: Replace the line ends LF and CR LF by CR.
// Parameter:   char *buffer                            text, changed in place
//              size_t count                            number of bytes
//              int *after_cr                           1 if the text before ended with CR
// Return:      size_t                                  number of bytes left
//-------------------------------------------------------------------------------------------------
static size_t q9_terminal_lines(char *buffer, size_t count, int *after_cr)
{
    size_t from, to = 0;

    for (from = 0; from < count; ++from) {
        char value = buffer[from];
        int paired = value == '\012' && *after_cr;
        *after_cr = value == '\015';
        if (!paired) buffer[to++] = value == '\012' ? '\015' : value;
    }
    return to;
}
#endif
