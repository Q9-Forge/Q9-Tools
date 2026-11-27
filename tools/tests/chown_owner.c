//-------------------------------------------------------------------------------------------------
// File:        chown_owner.c
//
// Description: Host test of the chown owner parser and of the -z option.
// Owner:       afoe / cla
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-11-18| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
//---------+-----+--------------------------------------------------------------------------+------

// Include the chown tool itself (CHOWN_SOURCE is set by check_chown_owner.py); its main
// becomes chown_command_main and its chown calls go to the stand-in below.
#define main chown_command_main
#define chown q9_test_chown
#include CHOWN_SOURCE
#undef chown
#undef main
static int called,recorded;

//-------------------------------------------------------------------------------------------------
// Function:    q9_test_chown
// Description: Stand-in for chown: accept only "fixture" and record the owner.
// Parameter:   const char *name                        file name
//              int owner                               owner id (group.user)
// Return:      int                                     0 for "fixture", -1 otherwise
//-------------------------------------------------------------------------------------------------
int q9_test_chown(const char *name,int owner)
{
    if (strcmp(name,"fixture")) return -1;
    ++called;recorded=owner;return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Check owner widths and overflow for 68k or x86, then run chown with an
//              owner and with -z=<file>.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, otherwise the failed check
//-------------------------------------------------------------------------------------------------
int main(int argc,char **argv)
{
    int owner;
    char *command[5];
    if (!parse_owner("12.34",&owner)) return 1;
#ifdef __Q9_X86__
    if ((unsigned int)owner!=0x000c0022U) return 2;
    if (!parse_owner("65535.65535",&owner) || (unsigned int)owner!=0xffffffffU) return 3;
    if (parse_owner("65536.1",&owner)) return 4;
#else
    if ((unsigned int)owner!=0x0c22U) return 2;
    if (!parse_owner("255.255",&owner) || owner!=65535) return 3;
    if (parse_owner("256.1",&owner)) return 4;
#endif
    if (parse_owner("429496729601.1",&owner) || parse_owner("1.429496729601",&owner) ||
        parse_owner("1.2tail",&owner) || parse_owner("1.",&owner) || parse_owner(".2",&owner)) return 5;
    command[0]="chown";command[1]="-s";command[2]="12.34";command[3]="fixture";command[4]=0;
    if (chown_command_main(4,command) || called!=1) return 6;
#ifdef __Q9_X86__
    if ((unsigned int)recorded!=0x000c0022U) return 7;
#else
    if (recorded!=0x0c22) return 7;
#endif
    if (argc!=2) return 8;
    command[2]=argv[1];command[3]="12.34";
    if (chown_command_main(4,command) || called!=2) return 9;
    return 0;
}
