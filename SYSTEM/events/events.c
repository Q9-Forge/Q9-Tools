//-------------------------------------------------------------------------------------------------
// File:        events.c
//
// Description: Show the event table of the system (ID, name, value, wait and signal increment,
//              use count) or delete a named event with -k.
// Owner:       afoe / cla
// Version:     0.20
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-04| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Reword usage message                                                     | gud
// 26-12-03| 0.20| List the event table with _os9_ev_info (columns as the reference events) | ada
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <events.h>
#include "../../include/q9_error.h"

#define EV_NAME_LEN   12             /* name field of an entry, not always terminated */
#define EV_ID_SHIFT   16             /* shown ID: event number in the high word, index below */
#define SHORT_SIGN    0x8000         /* sign bit of a 16-bit value */
#define SHORT_RANGE   0x10000        /* 2 to the power of 16 */

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   events [<opts>]\015", stdout);
    fputs("Purpose: show the event table, or delete an event\015", stdout);
    fputs("     -h            show event values in hexadecimal\015", stdout);
    fputs("     -k[=]name     delete the named event\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    signed_short
// Description: Sign-extend a 16-bit value. QCC loads every short with zero extension (its IR does
//              not tell short from unsigned short), so a wait increment of -1 would show as 65535;
//              remove this once the compiler extends signed shorts itself.
// Parameter:   int v                                   value as loaded (0..65535)
// Return:      int                                     value -32768..32767
//-------------------------------------------------------------------------------------------------
static int signed_short(int v)
{
    v = v & (SHORT_RANGE - 1);
    if (v & SHORT_SIGN) v = v - SHORT_RANGE;
    return v;
}

//-------------------------------------------------------------------------------------------------
// Function:    list_events
// Description: Print one line per used entry of the event table: ID ((event number << 16) |
//              table index, hexadecimal), name, value, wait increment, signal increment and use
//              count. The scan ends with the first error of _os9_ev_info (no further entry).
// Parameter:   int hex                                 1: values in hexadecimal
// Return:      int                                     number of events shown
//-------------------------------------------------------------------------------------------------
static int list_events(int hex)
{
    ev_infostr entry;
    char name[EV_NAME_LEN + 1];
    u_int32 index = 0;
    u_int32 id;
    int shown = 0;

    fputs("event ID      name        value     W-inc  S-inc  links\015", stdout);
    fputs("---------  ------------ ---------- ------ ------ ------\015", stdout);
    while (_os9_ev_info(&index, &entry) == 0) {
        memcpy(name, entry._ev_name, EV_NAME_LEN);
        name[EV_NAME_LEN] = 0;
        id = ((u_int32)entry._ev_eid << EV_ID_SHIFT) | index;
        if (hex)
            printf("%8lx   %-12s %10x %6d %6d %6u\015", (unsigned long)id, name, entry._ev_value,
                   signed_short(entry._ev_winc), signed_short(entry._ev_sinc), entry._ev_link);
        else
            printf("%8lx   %-12s %10d %6d %6d %6u\015", (unsigned long)id, name, entry._ev_value,
                   signed_short(entry._ev_winc), signed_short(entry._ev_sinc), entry._ev_link);
        shown++;
        index++;
    }
    return shown;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Delete the event named with -k, otherwise list the event table.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *kill = NULL;
    int hex = 0;
    int i;
    error_code err;

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-?")) { usage(); return 0; }
        if (!strcmp(argv[i], "-h")) hex = 1;
        else if (!strncmp(argv[i], "-k=", 3)) kill = argv[i] + 3;
        else if (!strcmp(argv[i], "-k") && i + 1 < argc) kill = argv[++i];
        else { fprintf(stderr, "unrecognized option '%s'\015", argv[i]); return 1; }
    }
    if (kill) {
        err = _os_ev_delete(kill);
        if (err) {
            fprintf(stderr, "can't delete event '%s' - Error #" Q9_ERROR_FORMAT "\015", kill, Q9_ERROR_ARGS(err));
            return 1;
        }
        return 0;
    }
    list_events(hex);
    return 0;
}
