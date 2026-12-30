//-------------------------------------------------------------------------------------------------
// File:        tftp_native.c
//
// Description: TFTP client (RFC 1350, octet mode) for the 64-bit systems. The network service
//              carries datagrams of up to 452 bytes, so the block size option (RFC 2348) asks
//              the server for smaller blocks. Lost packets are repeated.
// Owner:       afoe / cla
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-30| 0.10| Initial version                                                          | cla
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SPF/BSD/netdb.h>
#include <SPF/BSD/sys/select.h>
#include <SPF/BSD/unistd.h>

#define SERVER_PORT     69
#define PORT_LIMIT      65535
#define BLOCK_SIZE      448         // data bytes of a block, fits the datagram limit
#define BLOCK_TEXT      "448"       // the same as text for the request
#define HEADER_SIZE     4           // opcode and block number
#define PACKET_SIZE     (BLOCK_SIZE + HEADER_SIZE)
#define REPLY_SECONDS   2           // wait for an answer before the packet is repeated
#define ATTEMPTS        6           // transmissions of one packet

#define OP_READ         1
#define OP_WRITE        2
#define OP_DATA         3
#define OP_ACK          4
#define OP_ERROR        5
#define OP_OPTIONS      6           // the server accepted the options

struct transfer {
    int socket;
    struct sockaddr_in peer;        // request port at first, then the port the server answers from
    int answered;                   // peer has its final port
    unsigned char out[PACKET_SIZE]; // last packet sent, kept for repetition
    int out_size;
    unsigned char in[PACKET_SIZE];
};

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Syntax: tftp host get remote local [port]\r\n"
          "        tftp host put local remote [port]\r\n"
          "Function: transfer a file with TFTP, octet mode, port 69 by default\r\n"
          "     -?        display this help\r\n", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    word
// Description: Store a 16-bit value in network byte order.
// Parameter:   unsigned char *p                        receives two bytes
//              unsigned int value                      value
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void word(unsigned char *p, unsigned int value)
{
    p[0] = (unsigned char)(value >> 8);
    p[1] = (unsigned char)value;
}

//-------------------------------------------------------------------------------------------------
// Function:    fetch
// Description: Read a 16-bit value in network byte order.
// Parameter:   const unsigned char *p                  two bytes
// Return:      unsigned int                            value
//-------------------------------------------------------------------------------------------------
static unsigned int fetch(const unsigned char *p)
{
    return (unsigned int)p[0] << 8 | p[1];
}

//-------------------------------------------------------------------------------------------------
// Function:    append
// Description: Append a string with its terminator to the request.
// Parameter:   struct transfer *t                      transfer
//              const char *text                        string
// Return:      int                                     1 on success, 0 if it does not fit
//-------------------------------------------------------------------------------------------------
static int append(struct transfer *t, const char *text)
{
    int size = (int)strlen(text) + 1;

    if (size > (int)sizeof t->out - t->out_size) return 0;
    memcpy(t->out + t->out_size, text, (size_t)size);
    t->out_size += size;
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    transmit
// Description: Send the current packet to the server.
// Parameter:   struct transfer *t                      transfer
// Return:      int                                     1 on success, 0 on error
//-------------------------------------------------------------------------------------------------
static int transmit(struct transfer *t)
{
    return sendto(t->socket, t->out, (size_t)t->out_size, 0, (struct sockaddr *)&t->peer,
                  sizeof t->peer) == t->out_size;
}

//-------------------------------------------------------------------------------------------------
// Function:    receive
// Description: Wait for one packet of this transfer. The first answer fixes the server port;
//              packets from other addresses or ports are ignored.
// Parameter:   struct transfer *t                      transfer
// Return:      int                                     size of the packet, 0 on timeout,
//                                                      -1 on a network error
//-------------------------------------------------------------------------------------------------
static int receive(struct transfer *t)
{
    struct sockaddr_in from;
    socklen_t size;
    fd_set readable;
    struct timeval limit;
    int n;

    for (;;) {
        FD_ZERO(&readable);
        FD_SET(t->socket, &readable);
        limit.tv_sec = REPLY_SECONDS;
        limit.tv_usec = 0;
        n = select(t->socket + 1, &readable, NULL, NULL, &limit);
        if (n <= 0) return n;
        size = sizeof from;
        n = (int)recvfrom(t->socket, t->in, sizeof t->in, 0, (struct sockaddr *)&from, &size);
        if (n < 0) return -1;
        if (n < HEADER_SIZE || from.sin_addr.s_addr != t->peer.sin_addr.s_addr) continue;
        if (t->answered && from.sin_port != t->peer.sin_port) continue;
        t->peer.sin_port = from.sin_port;
        t->answered = 1;
        return n;
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    exchange
// Description: Send the current packet until the expected answer arrives.
// Parameter:   struct transfer *t                      transfer
//              unsigned int op                         expected opcode
//              unsigned int block                      expected block number
//              int options                             1: OP_OPTIONS is a valid answer as well
// Return:      int                                     size of the answer, -1 on error (reported)
//-------------------------------------------------------------------------------------------------
static int exchange(struct transfer *t, unsigned int op, unsigned int block, int options)
{
    int attempt;
    int n;

    for (attempt = 0; attempt < ATTEMPTS; ++attempt) {
        if (!transmit(t)) break;
        while ((n = receive(t)) > 0) {
            unsigned int got = fetch(t->in);
            if (got == OP_ERROR) {
                if (n > (int)sizeof t->in - 1) n = (int)sizeof t->in - 1;
                t->in[n] = 0;
                fprintf(stderr, "tftp: server error %u: %s\r\n", fetch(t->in + 2),
                        (char *)t->in + HEADER_SIZE);
                return -1;
            }
            if (options && got == OP_OPTIONS) return n;
            if (got == op && fetch(t->in + 2) == block) return n;
        }
        if (n < 0) break;
    }
    fputs(attempt == ATTEMPTS ? "tftp: no answer from the server\r\n" : "tftp: network error\r\n",
          stderr);
    return -1;
}

//-------------------------------------------------------------------------------------------------
// Function:    acknowledge
// Description: Make the acknowledgement of a block the current packet.
// Parameter:   struct transfer *t                      transfer
//              unsigned int block                      block number
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void acknowledge(struct transfer *t, unsigned int block)
{
    word(t->out, OP_ACK);
    word(t->out + 2, block);
    t->out_size = HEADER_SIZE;
}

//-------------------------------------------------------------------------------------------------
// Function:    accepted
// Description: Check that the server uses the requested block size. Without that its blocks do
//              not fit into a datagram of this system.
// Parameter:   struct transfer *t                      transfer, its answer is the option packet
//              int size                                size of the answer
// Return:      int                                     1 if accepted, 0 if not (reported)
//-------------------------------------------------------------------------------------------------
static int accepted(struct transfer *t, int size)
{
    static const char option[] = "blksize\0" BLOCK_TEXT;
    int at;

    for (at = 2; fetch(t->in) == OP_OPTIONS && at + (int)sizeof option <= size; ++at) {
        int i = 0;
        while (i < (int)sizeof option &&
               (t->in[at + i] | (option[i] >= 'a' ? 0x20 : 0)) == (unsigned char)option[i]) ++i;
        if (i == (int)sizeof option) return 1;
    }
    fputs("tftp: the server does not support a block size of " BLOCK_TEXT " bytes\r\n", stderr);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    get
// Description: Receive the file. The last block is shorter than the others.
// Parameter:   struct transfer *t                      transfer with the request as packet
//              FILE *file                              local file
// Return:      long                                    bytes received, -1 on error (reported)
//-------------------------------------------------------------------------------------------------
static long get(struct transfer *t, FILE *file)
{
    unsigned int block = 0;
    long total = 0;
    int n = exchange(t, OP_DATA, 1, 1);

    if (n < 0 || !accepted(t, n)) return -1;
    do {
        acknowledge(t, block);
        block = (block + 1) & 0xffff;
        n = exchange(t, OP_DATA, block, 0);
        if (n < 0) return -1;
        n -= HEADER_SIZE;
        if (n > 0 && fwrite(t->in + HEADER_SIZE, 1, (size_t)n, file) != (size_t)n) {
            fputs("tftp: can't write the local file\r\n", stderr);
            return -1;
        }
        total += n;
    } while (n == BLOCK_SIZE);
    acknowledge(t, block);
    (void)transmit(t);
    // The server repeats its last block if this acknowledgement got lost.
    if (receive(t) > 0) (void)transmit(t);
    return total;
}

//-------------------------------------------------------------------------------------------------
// Function:    put
// Description: Send the file. A block shorter than the others, possibly empty, ends it.
// Parameter:   struct transfer *t                      transfer with the request as packet
//              FILE *file                              local file
// Return:      long                                    bytes sent, -1 on error (reported)
//-------------------------------------------------------------------------------------------------
static long put(struct transfer *t, FILE *file)
{
    unsigned int block = 0;
    long total = 0;
    int n = exchange(t, OP_ACK, 0, 1);

    if (n < 0 || !accepted(t, n)) return -1;
    do {
        n = (int)fread(t->out + HEADER_SIZE, 1, BLOCK_SIZE, file);
        if (ferror(file)) { fputs("tftp: can't read the local file\r\n", stderr); return -1; }
        block = (block + 1) & 0xffff;
        word(t->out, OP_DATA);
        word(t->out + 2, block);
        t->out_size = HEADER_SIZE + n;
        if (exchange(t, OP_ACK, block, 0) < 0) return -1;
        total += n;
    } while (n == BLOCK_SIZE);
    return total;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse host, direction and file names and run the transfer.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    static struct transfer t;
    struct hostent *host;
    FILE *file;
    long total = -1;
    int receive_file;
    int port = SERVER_PORT;

    if (argc > 1 && !strcmp(argv[1], "-?")) { usage(); return 0; }
    if (argc < 5 || argc > 6 || (strcmp(argv[2], "get") && strcmp(argv[2], "put"))) {
        usage();
        return 1;
    }
    if (argc == 6) port = atoi(argv[5]);
    if (port <= 0 || port > PORT_LIMIT) { fputs("tftp: illegal port\r\n", stderr); return 1; }
    receive_file = !strcmp(argv[2], "get");
    word(t.out, receive_file ? OP_READ : OP_WRITE);
    t.out_size = 2;
    if (!append(&t, argv[receive_file ? 3 : 4]) || !append(&t, "octet") ||
        !append(&t, "blksize") || !append(&t, BLOCK_TEXT)) {
        fputs("tftp: file name too long\r\n", stderr);
        return 1;
    }
    host = gethostbyname(argv[1]);
    if (!host) { fprintf(stderr, "tftp: unknown host %s\r\n", argv[1]); return 1; }
    t.peer.sin_family = AF_INET;
    t.peer.sin_port = htons((uint16_t)port);
    memcpy(&t.peer.sin_addr, host->h_addr, sizeof t.peer.sin_addr);
    file = fopen(argv[receive_file ? 4 : 3], receive_file ? "wb" : "rb");
    if (!file) {
        fprintf(stderr, "tftp: can't open %s\r\n", argv[receive_file ? 4 : 3]);
        return 1;
    }
    t.socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (t.socket < 0) fputs("tftp: network unavailable\r\n", stderr);
    else {
        total = receive_file ? get(&t, file) : put(&t, file);
        close(t.socket);
    }
    if (fclose(file) != 0) total = -1;
    if (total < 0) {
        if (receive_file) (void)remove(argv[4]);
        return 1;
    }
    printf("%ld bytes %s\r\n", total, receive_file ? "received" : "sent");
    return 0;
}
