//-------------------------------------------------------------------------------------------------
// File:        code
//
// Description: Show the hexadecimal value of every byte a terminal key sends. Turns off echo,
//              pause, end-of-file and the signal characters on standard input, reads byte by
//              byte and ends on the terminal's interrupt or quit character (OS-9 "code").
// Owner:       afoe
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-29| 0.10| Initial version for the native ports                                     | ada
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <modes.h>
#include <scf.h>
#include <sg_codes.h>
#include "../../include/q9_error.h"

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   code\015", stdout);
    fputs("Purpose: show the hex value of each byte a key sends\015", stdout);
    fputs("         the interrupt or quit key (usually ^C or ^E) ends code\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    show
// Description: Print one received byte as character (or ^X notation) and hex value.
// Parameter:   unsigned c                              received byte
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void show(unsigned c)
{
    if (c < 0x20) printf("^%c -> %02X\015", (int)(c + '@'), c);
    else if (c == 0x7F) printf("^? -> 7F\015");
    else if (c < 0x7F) printf("%c  -> %02X\015", (int)c, c);
    else printf("   -> %02X\015", c);
    fflush(stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Switch standard input to raw single-byte reading, print each byte, restore.
// Parameter:   int argc                                argument count
//              char **argv                             argument vector
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    scf_path_opts saved;
    scf_path_opts raw;
    error_code error;
    unsigned intr;
    unsigned quit;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-?")) { usage(); return 0; }
        if (argv[i][0] == '-') { fprintf(stderr, "code: unknown option '%s'\015", argv[i]); return 1; }
        fputs("code: takes no arguments\015", stderr);
        return 1;
    }
    error = _os_gs_popt(0, &saved);
    if (error) { Q9_REPORT(error, "code: standard input is not a terminal - "); return 1; }
    intr = saved.pd_intr;
    quit = saved.pd_quit;
    raw = saved;
    raw.pd_echo = 0;
    raw.pd_pause = 0;
    raw.pd_eofch = 0;
    raw.pd_intr = 0;
    raw.pd_quit = 0;
    error = _os_ss_popt(0, &raw);
    if (error) { Q9_REPORT(error, "code: cannot change terminal options - "); return 1; }
    fputs("Press keys; ", stdout);
    if (intr || quit) {
        if (intr) printf("^%c", (int)(intr < 0x20 ? intr + '@' : '?'));
        if (intr && quit) fputs(" or ", stdout);
        if (quit) printf("^%c", (int)(quit < 0x20 ? quit + '@' : '?'));
        fputs(" ends.\015", stdout);
    } else {
        fputs("no interrupt or quit key is set, end with the reset key.\015", stdout);
    }
    fflush(stdout);
    for (;;) {
        unsigned char c;
        u_int32 count = 1;
        error = _os_read(0, &c, &count);
        if (error || count != 1) break;
        if ((intr && c == intr) || (quit && c == quit)) break;
        show(c);
    }
    _os_ss_popt(0, &saved);
    if (error && error != 211) { Q9_REPORT(error, "code: read error - "); return 1; }
    return 0;
}
