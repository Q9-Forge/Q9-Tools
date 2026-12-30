//-------------------------------------------------------------------------------------------------
// File:        telnet_native.c
//
// Description: Interactive TCP terminal for the 64-bit systems: keys go out as they are typed
//              and output appears as it arrives. Speaks the Telnet option protocol (RFC 854)
//              when the server does, so it also serves plain text protocols.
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
#include <SPF/BSD/errno.h>
#include <SPF/BSD/unistd.h>
#include "q9rt.h"
#include "q9scf_options.h"

#define DEFAULT_PORT    23
#define PORT_LIMIT      65535
#define KEY_ESCAPE      0x1d        // Ctrl-] ends the session
#define POLL_TICKS      2           // pause while neither side has data

// Telnet commands (RFC 854) and the options answered here
#define TELNET_IAC      255
#define TELNET_DONT     254
#define TELNET_DO       253
#define TELNET_WONT     252
#define TELNET_WILL     251
#define TELNET_SB       250
#define TELNET_SE       240
#define OPTION_ECHO     1           // server echoes the keys
#define OPTION_SGA      3           // no "go ahead", character at a time

enum state { TEXT, COMMAND, OPTION, SUBOPTION, SUBOPTION_IAC };

struct session {
    int socket;
    int state;                      // enum state
    int verb;                       // WILL, WONT, DO or DONT waiting for its option
    int telnet;                     // the server speaks the option protocol
    int echo;                       // the server echoes, so the keys are not shown here
    int after_cr;                   // last received character was a CR
};

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Syntax: telnet host [port]\r\n"
          "Function: interactive TCP terminal, port 23 by default\r\n"
          "     Ctrl-]    end the session\r\n"
          "     -?        display this help\r\n", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    send_all
// Description: Send a complete buffer.
// Parameter:   int fd                                  socket
//              const unsigned char *data               bytes to send
//              int size                                number of bytes
// Return:      int                                     0 on success, -1 on error
//-------------------------------------------------------------------------------------------------
static int send_all(int fd, const unsigned char *data, int size)
{
    while (size > 0) {
        int sent = (int)send(fd, data, (size_t)size, 0);
        if (sent <= 0) return -1;
        data += sent;
        size -= sent;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    answer
// Description: Answer an option request. Server echo and character mode are welcome, everything
//              else is refused. Agreeing to a state that already holds stays silent, as the
//              protocol requires, to avoid endless negotiation.
// Parameter:   struct session *s                       session
//              int option                              option number
// Return:      int                                     0 on success, -1 on error
//-------------------------------------------------------------------------------------------------
static int answer(struct session *s, int option)
{
    static unsigned char agreed[256];
    unsigned char reply[3];
    int wanted = option == OPTION_ECHO || option == OPTION_SGA;

    reply[0] = TELNET_IAC;
    reply[2] = (unsigned char)option;
    if (s->verb == TELNET_WILL) {
        if (option == OPTION_ECHO) s->echo = 1;
        if (wanted && agreed[option]) return 0;
        agreed[option] = (unsigned char)wanted;
        reply[1] = (unsigned char)(wanted ? TELNET_DO : TELNET_DONT);
    } else if (s->verb == TELNET_WONT) {
        if (option == OPTION_ECHO) s->echo = 0;
        if (!agreed[option]) return 0;
        agreed[option] = 0;
        reply[1] = TELNET_DONT;
    } else if (s->verb == TELNET_DO) {
        reply[1] = (unsigned char)(option == OPTION_SGA ? TELNET_WILL : TELNET_WONT);
    } else {
        return 0;
    }
    return send_all(s->socket, reply, sizeof reply);
}

//-------------------------------------------------------------------------------------------------
// Function:    receive
// Description: Show received text and handle the commands inside it. Lines may end with CR, LF
//              or both; the terminal gets both.
// Parameter:   struct session *s                       session
//              const unsigned char *data               received bytes
//              int size                                number of bytes
// Return:      int                                     0 on success, -1 on error
//-------------------------------------------------------------------------------------------------
static int receive(struct session *s, const unsigned char *data, int size)
{
    char text[1024];
    int used = 0;

    for (; size > 0; --size) {
        int c = *data++;
        switch (s->state) {
        case TEXT:
            if (c == TELNET_IAC) { s->state = COMMAND; s->telnet = 1; break; }
            if (used > (int)sizeof text - 2) { (void)q9_write(1, text, (uint32_t)used); used = 0; }
            if (c == '\n') {
                if (!s->after_cr) text[used++] = '\r';
                text[used++] = '\n';
            } else if (c != 0) {
                text[used++] = (char)c;
            }
            if (c != 0) s->after_cr = c == '\r';
            break;
        case COMMAND:
            s->state = TEXT;
            if (c == TELNET_IAC) text[used++] = (char)c;
            else if (c == TELNET_SB) s->state = SUBOPTION;
            else if (c >= TELNET_WILL) { s->verb = c; s->state = OPTION; }
            break;
        case OPTION:
            s->state = TEXT;
            if (answer(s, c) != 0) return -1;
            break;
        case SUBOPTION:
            if (c == TELNET_IAC) s->state = SUBOPTION_IAC;
            break;
        default:
            s->state = c == TELNET_SE ? TEXT : SUBOPTION;
            break;
        }
    }
    if (used > 0) (void)q9_write(1, text, (uint32_t)used);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    type
// Description: Send typed keys. Enter becomes CR LF, and the keys are shown here unless the
//              server echoes them.
// Parameter:   struct session *s                       session
//              const unsigned char *keys               typed bytes
//              int size                                number of bytes
// Return:      int                                     0 on success, -1 on error, 1 on Ctrl-]
//-------------------------------------------------------------------------------------------------
static int type(struct session *s, const unsigned char *keys, int size)
{
    unsigned char out[128];
    int used = 0;

    while (size-- > 0) {
        int c = *keys++;
        if (c == KEY_ESCAPE) return send_all(s->socket, out, used) != 0 ? -1 : 1;
        if (c == '\r' || c == '\n') {
            out[used++] = '\r';
            out[used++] = '\n';
            if (!s->echo) (void)q9_write(1, "\r\n", 2);
            continue;
        }
        if (c == TELNET_IAC && s->telnet) out[used++] = TELNET_IAC;
        out[used++] = (unsigned char)c;
        if (!s->echo) {
            if (c == '\b' || c == 0x7f) (void)q9_write(1, "\b \b", 3);
            else if (c >= ' ') (void)q9_write(1, keys - 1, 1);
        }
    }
    return send_all(s->socket, out, used);
}

//-------------------------------------------------------------------------------------------------
// Function:    talk
// Description: Pass data in both directions until one side ends the session.
// Parameter:   struct session *s                       connected session
// Return:      int                                     0 after an orderly end, 1 on error
//-------------------------------------------------------------------------------------------------
static int talk(struct session *s)
{
    unsigned char buffer[440];
    unsigned char keys[32];
    int input = 1;

    for (;;) {
        int idle = 1;
        int n = (int)recv(s->socket, buffer, sizeof buffer, MSG_DONTWAIT);
        if (n > 0) {
            if (receive(s, buffer, n) != 0) return 1;
            idle = 0;
        } else if (n == 0) {
            fputs("\r\nConnection closed by the server\r\n", stdout);
            return 0;
        } else if (errno != EAGAIN) {
            fputs("\r\nConnection lost\r\n", stderr);
            return 1;
        }
        n = input ? (int)q9_ready(0) : 0;
        if (n > 0) {
            n = q9_read(0, keys, n > (int)sizeof keys ? sizeof keys : (uint32_t)n);
            if (n > 0) {
                int rc = type(s, keys, n);
                if (rc < 0) return 1;
                if (rc > 0) { fputs("\r\nSession ended\r\n", stdout); return 0; }
                idle = 0;
            }
        }
        // End of a redirected input file: the server still gets to finish its answer.
        if (input && n < 0 && n != -Q9_ERR_NOTRDY && n != -Q9_ERR_EAGAIN) {
            input = 0;
            (void)shutdown(s->socket, SHUT_WR);
        }
        if (idle && q9_sleep(POLL_TICKS) < 0) return 0;
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Connect, switch the terminal to single keys for the session and restore it.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    static struct q9a_scf_path_options saved, raw;
    struct session s;
    struct sockaddr_in address;
    struct hostent *host;
    int port = DEFAULT_PORT;
    int terminal;
    int status;

    if (argc > 1 && !strcmp(argv[1], "-?")) { usage(); return 0; }
    if (argc < 2 || argc > 3 || argv[1][0] == '-') { usage(); return 1; }
    if (argc == 3) port = atoi(argv[2]);
    if (port <= 0 || port > PORT_LIMIT) { fputs("telnet: illegal port\r\n", stderr); return 1; }
    host = gethostbyname(argv[1]);
    if (!host) { fprintf(stderr, "telnet: unknown host %s\r\n", argv[1]); return 1; }
    memset(&address, 0, sizeof address);
    address.sin_family = AF_INET;
    address.sin_port = htons((uint16_t)port);
    memcpy(&address.sin_addr, host->h_addr, sizeof address.sin_addr);
    memset(&s, 0, sizeof s);
    s.socket = socket(AF_INET, SOCK_STREAM, 0);
    if (s.socket < 0) { fputs("telnet: network unavailable\r\n", stderr); return 1; }
    printf("Trying %s...\r\n", inet_ntoa(address.sin_addr));
    if (connect(s.socket, (struct sockaddr *)&address, sizeof address) < 0) {
        fputs("telnet: connection failed\r\n", stderr);
        close(s.socket);
        return 1;
    }
    fputs("Connected, Ctrl-] ends the session\r\n", stdout);
    terminal = q9_getopt(0, (char *)&saved) >= 0;
    if (terminal) {
        raw = saved;
        raw.pd_echo = raw.pd_intr = raw.pd_quit = 0;    // every key belongs to the session
        (void)q9_setopt(0, (char *)&raw);
    }
    status = talk(&s);
    if (terminal) (void)q9_setopt(0, (char *)&saved);
    close(s.socket);
    return status;
}
