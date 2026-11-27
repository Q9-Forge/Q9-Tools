//-------------------------------------------------------------------------------------------------
// File:        intent.c
//
// Description: Print the network interface intent entries from the NetDB library.
// Owner:       afoe / cla
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-10| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <SPF/BSD/netdb.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void){puts("Syntax: intent [-?]\015Function: display network interface intent data\015");}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Print all strings returned by getintent.
// Parameter:   int n                                   number of command line arguments
//              char **v                                command line arguments
// Return:      int                                     0 on success, 1 on error or no entries
//-------------------------------------------------------------------------------------------------
int main(int n, char **v) {char*s;if(n>1&&!strcmp(v[1],"-?")){usage();return 0;}if(n>1){usage();return 1;}s=getintent();if(!s){puts("no interface intent entries");return 1;}while(s){puts(s);s=getintent();}endintent();return 0;}
