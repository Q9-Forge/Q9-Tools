//-------------------------------------------------------------------------------------------------
// File:        clear.c
//
// Description: Clear the terminal screen (UNIX clear). Sends ANSI home + clear screen + clear
//              scrollback (\033[H\033[2J\033[3J).
// Owner:       afoe
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//-------------------------------------------------------------------------------------------------

#include "../common/unix.h"

static void usage(void)
{
    fputs("Usage:    clear [-?]" U_NL, stdout);
    fputs("Purpose:  clear the terminal screen" U_NL, stdout);
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "-?") == 0) {
        usage();
        return 0;
    }
    fputs("\033[H\033[2J\033[3J", stdout);
    fflush(stdout);
    return 0;
}
