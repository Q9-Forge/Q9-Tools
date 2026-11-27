//-------------------------------------------------------------------------------------------------
// File:        devs.c
//
// Description: Display information about the system device table.
// Owner:       afoe / cla
// Version:     0.12
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-04| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Reword usage and diagnostic messages                                     | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <setsys.h>

extern int _getsys(int, int);

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    devs [<opts>]\015", stdout);
    fputs("Purpose:  show system device table entries\015", stdout);
    fputs("Options:\015     -?  show this help message\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Print the address (Q9/x86) or the size and address of the device table
//              read from the system globals (Q9/68k). The table entries are in kernel
//              memory and are not copied.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    int count;
    int entry_size;
    long table_address;
    int index;

    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) {
            usage();
            return 0;
        }
        if (**argv == '-')
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
        else
            fprintf(stderr, "unexpected argument '%s'\015", *argv);
        return 1;
    }
#ifdef __Q9_X86__
    {
        u_int32 address;
        error_code error=q9_x86_device_list(&address);
        if (error) { fprintf(stderr,"can't get device list (error %d)\015",error); return 1; }
        printf("Device list address: $%08lx\015",(unsigned long)address);
        return 0;
    }
#else
    count = _getsys(D_DevCnt, 0x80000002);
    entry_size = _getsys(D_DevSiz, 0x80000002);
    table_address = _getsys(D_DevTbl, 0x80000004);
    if (count < 0 || entry_size < 0 || table_address < 0) {
        fputs("can't get system device table information\015", stderr);
        return 1;
    }
    fputs("Device table is in kernel memory; showing safe table metadata.\015",
          stdout);
    printf("Entries: %d  Entry size: %d  Table: $%08lx\015", count,
           entry_size, (unsigned long)table_address);
    fputs(" Slot   Driver/descriptor names require a kernel-side copy\015",
          stdout);
    for (index = 0; index < count; ++index)
        printf(" %3d    <kernel device entry>\015", index);
    return 0;
#endif
}
