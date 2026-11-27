//-------------------------------------------------------------------------------------------------
// File:        netstat.c
//
// Description: Display the IPv4 routing table, read through the NetDB route functions.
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
// 26-11-26| 0.12| Reword usage and diagnostic messages                                     | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <string.h>
#include <SPF/BSD/netdb.h>
#include <SPF/BSD/netinet/in.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Syntax: netstat [<opts>]\015", stdout);
    fputs("Function: display the IPv4 routing table\015", stdout);
    fputs("     -r        display routes (default)\015", stdout);
    fputs("     -n        display numeric addresses (default)\015", stdout);
    fputs("     -?        display this help\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    address
// Description: Format a socket address as dotted IPv4 text, or "*" for other families.
// Parameter:   const struct sockaddr *sa               socket address
//              char *out                               receives the text (at least 16 bytes)
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void address(const struct sockaddr *sa, char *out)
{
    const struct sockaddr_in *in = (const struct sockaddr_in *)sa;
    if (sa->sa_family == AF_INET)
        strcpy(out, inet_ntoa(in->sin_addr));
    else
        strcpy(out, "*");
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and print one line per route (getroutent).
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    struct rtreq *route;
    char dst[32], gateway[32], mask[32];
    int show = 1;
    while (--argc > 0) {
        ++argv;
        if (!strcmp(*argv, "-?")) { usage(); return 0; }
        if (!strcmp(*argv, "-r")) { show = 1; continue; }
        if (!strcmp(*argv, "-n")) { continue; }
        fprintf(stderr, "unrecognized option '%s'\015", *argv);
        return 1;
    }
    if (!show) return 0;
    puts("Destination       Gateway           Netmask           Flags");
    route = getroutent();
    while (route) {
        address(&route->dst, dst);
        address(&route->gateway, gateway);
        address(&route->netmask, mask);
        printf("%-17s %-17s %-17s %04x\015",
               dst, gateway, mask, route->flags);
        route = getroutent();
    }
    endroutent();
    return 0;
}
