//-------------------------------------------------------------------------------------------------
// File:        beam.c
//
// Description: Send a series of numbered 1000-byte UDP test packets to a host and port.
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
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <modes.h>
#include <SPF/BSD/sys/types.h>
#include <SPF/BSD/sys/socket.h>
#include <SPF/BSD/netinet/in.h>
#include <SPF/BSD/netdb.h>

extern int getstat(int, int, void *);
extern int setstat(int, int, void *);

//-------------------------------------------------------------------------------------------------
// Function:    _os_getstat
// Description: Provide _os_getstat on top of the getstat library call.
// Parameter:   int p                                   path number
//              unsigned long c                         status code
//              void *b                                 parameter block
// Return:      int                                     result of getstat
//-------------------------------------------------------------------------------------------------
int _os_getstat(int p, unsigned long c, void *b) { return getstat(p, (int)c, b); }

//-------------------------------------------------------------------------------------------------
// Function:    _os_setstat
// Description: Provide _os_setstat on top of the setstat library call.
// Parameter:   int p                                   path number
//              unsigned long c                         status code
//              void *b                                 parameter block
// Return:      int                                     result of setstat
//-------------------------------------------------------------------------------------------------
int _os_setstat(int p, unsigned long c, void *b) { return setstat(p, (int)c, b); }

// packet size in bytes (12-byte header included) and default UDP port
#define PACKET_SIZE 1000
#define DEFAULT_PORT 20000

// Test packet, all numbers in network byte order: type 1 = first, 2 = data, 3 = last packet;
// size = PACKET_SIZE; count = sequence number starting at 0.
struct beam_packet {
    u_int32 type;
    u_int32 size;
    u_int32 count;
    char data[PACKET_SIZE - 12];
};

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Syntax: beam [<opts>] host count [port]\015", stdout);
    fputs("Function: send UDP test packets\015", stdout);
    fputs("     -?        display this help\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line, resolve the host and send count + 1 packets
//              (packet 0 up to packet count).
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *host_name;
    struct hostent *host;
    struct sockaddr_in addr;
    struct beam_packet packet;
    int s, count, port = DEFAULT_PORT, i;
    unsigned long numeric;

    if (argc > 1 && !strcmp(argv[1], "-?")) { usage(); return 0; }
    if (argc < 3 || argc > 4) { usage(); return 1; }
    host_name = argv[1];
    count = atoi(argv[2]);
    if (count <= 0) { fputs("count must be positive\015", stderr); return 1; }
    if (argc == 4) { port = atoi(argv[3]); if (port <= 0 || port > 65535) { fputs("illegal port\015", stderr); return 1; } }
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    host = gethostbyname(host_name);
    if (host) memcpy(&addr.sin_addr.s_addr, host->h_addr, 4);
    else {
        numeric = inet_addr(host_name);
        if (numeric == (unsigned long)-1) { fprintf(stderr, "unknown host %s\015", host_name); return 1; }
        addr.sin_addr.s_addr = numeric;
    }
    addr.sin_port = htons((u_short)port);
    s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) { fputs("unable to create UDP socket\015", stderr); return 1; }
    memset(&packet, 0, sizeof packet);
    packet.size = htonl(PACKET_SIZE);
    for (i = 0; i <= count; ++i) {
        packet.type = htonl(i == 0 ? 1 : (i >= count ? 3 : 2));
        packet.count = htonl((u_int32)i);
        if (sendto(s, (char *)&packet, PACKET_SIZE, 0,
                   (struct sockaddr *)&addr, sizeof addr) < 0) {
            fputs("send failed\015", stderr); _os_close(s); return 1;
        }
    }
    _os_close(s);
    printf("sent %d packets to %s:%d\015", count + 1, host_name, port);
    return 0;
}
