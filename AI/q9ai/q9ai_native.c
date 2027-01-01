//-------------------------------------------------------------------------------------------------
// File:        q9ai_native.c
//
// Description: Terminal, AI channel and program start of q9ai on the 64-bit systems. q9ai waits
//              for the bridge on a TCP port, so the computer with the AI needs no open port.
//              After a lost connection only the same computer may connect again.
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
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <modes.h>
#include <SPF/BSD/sys/types.h>
#include <SPF/BSD/sys/socket.h>
#include <SPF/BSD/netinet/in.h>
#include <SPF/BSD/arpa/inet.h>
#include <SPF/BSD/errno.h>
#include "q9rt.h"
#include "q9socket.h"
#include "q9scf_options.h"

#define PORT_LIMIT      65535
#define CHUNK           440         // bytes per network request
#define OUT_SIZE        1024        // collected terminal output
#define POLL_TICKS      2           // pause while there is nothing to do
#define RETRY_TICKS     300         // time for the bridge to connect again
#define SHELL           "q9sh"
#define NO_INPUT        "/dd/q9ai.in"   // empty file, exists while a command runs
#define STANDARD_PATHS  3

static int listener = -1;
static int peer = -1;               // connection, -1 while there is none
static struct in_addr partner;      // address of the first connection
static int partner_known;
static char received[CHUNK];
static int received_used, received_size;
static char out[OUT_SIZE];
static int out_used;

//-------------------------------------------------------------------------------------------------
// Function:    ai_flush
// Description: Write the collected terminal output.
// Parameter:   void                                    no parameter
// Return:      int                                     0
//-------------------------------------------------------------------------------------------------
int ai_flush(void)
{
    if (out_used) (void)fwrite(out, 1, (size_t)out_used, stdout);
    out_used = 0;
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_print
// Description: Collect terminal output. Line ends become CR, which the terminal completes.
// Parameter:   const char *data                        text
//              size_t size                             length of the text
// Return:      size_t                                  length of the text
//-------------------------------------------------------------------------------------------------
size_t ai_print(const char *data, size_t size)
{
    size_t i;

    for (i = 0; i < size; ++i) {
        if (out_used == OUT_SIZE) (void)ai_flush();
        out[out_used++] = data[i] == '\n' ? '\r' : data[i];
    }
    return size;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_printf
// Description: Formatted terminal output, collected until ai_flush.
// Parameter:   const char *format                      format and its values
// Return:      int                                     length of the text
//-------------------------------------------------------------------------------------------------
int ai_printf(const char *format, ...)
{
    char text[512];
    va_list values;
    int size;

    va_start(values, format);
    size = vsnprintf(text, sizeof text, format, values);
    va_end(values);
    if (size > (int)sizeof text - 1) size = (int)sizeof text - 1;
    if (size > 0) (void)ai_print(text, (size_t)size);
    return size;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_error
// Description: Formatted message to standard error.
// Parameter:   const char *format                      format and its values
// Return:      int                                     length of the text
//-------------------------------------------------------------------------------------------------
int ai_error(const char *format, ...)
{
    char text[256];
    va_list values;
    int size;
    int i;

    (void)ai_flush();
    va_start(values, format);
    size = vsnprintf(text, sizeof text, format, values);
    va_end(values);
    for (i = 0; text[i]; ++i) if (text[i] == '\n') text[i] = '\r';
    fputs(text, stderr);
    return size;
}

//-------------------------------------------------------------------------------------------------
// Function:    connected
// Description: Accept a waiting connection. Once a computer has connected, others are refused.
// Parameter:   void                                    no parameter
// Return:      int                                     1 if there is a connection
//-------------------------------------------------------------------------------------------------
static int connected(void)
{
    struct q9_socket_info info;
    struct in_addr from;
    int path;

    if (peer >= 0) return 1;
    path = q9_accept(listener);
    if (path < 0) return 0;
    if (q9_getstat((uint32_t)path, Q9_SS_ENDPOINT, &info) < 0) { (void)q9_close((uint32_t)path); return 0; }
    memcpy(&from, info.peer, sizeof info.peer);
    if (partner_known && memcmp(&from, &partner, sizeof from) != 0) {
        (void)q9_close((uint32_t)path);
        return 0;
    }
    partner = from;
    partner_known = 1;
    peer = path;
    received_used = received_size = 0;
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_listen
// Description: Wait until the bridge connects.
// Parameter:   const char *port                        TCP port as text
// Return:      int                                     path of the channel, -1 on error
//-------------------------------------------------------------------------------------------------
int ai_listen(const char *port)
{
    struct sockaddr_in address;
    struct q9_socket_info info;
    int number = atoi(port);
    int control;

    if (number <= 0 || number > PORT_LIMIT) { ai_error("q9ai: invalid port %s\n", port); return -1; }
    listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) { ai_error("q9ai: the network is not available\n"); return -1; }
    memset(&address, 0, sizeof address);
    address.sin_family = AF_INET;
    address.sin_port = htons((uint16_t)number);
    if (bind(listener, (struct sockaddr *)&address, sizeof address) < 0 || listen(listener, 1) < 0) {
        ai_error("q9ai: can't listen on port %d: no network, or the port is in use\n", number);
        return -1;
    }
    control = q9_socket(Q9_SOCK_CONTROL);
    memset(&info, 0, sizeof info);
    if (control >= 0) {
        (void)q9_getstat((uint32_t)control, Q9_SS_IFINFO, &info);
        (void)q9_close((uint32_t)control);
    }
    ai_printf("Warte auf die AI-Bridge, Port %d. Ctrl-C bricht ab.\n"
              "Auf dem Rechner mit der KI starten:\n  q9ai_bridge.py --native --host %u.%u.%u.%u --port %d\n",
              number, info.address[0], info.address[1], info.address[2], info.address[3], number);
    (void)ai_flush();
    while (!connected()) if (q9_sleep(POLL_TICKS) < 0) return -1;
    ai_printf("Verbunden mit %s\n", inet_ntoa(partner));
    (void)ai_flush();
    return peer;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_ready
// Description: Number of bytes that can be read without waiting. Path 0 is the terminal, every
//              other one stands for the channel, which may have been replaced meanwhile.
// Parameter:   int path                                path
// Return:      int                                     number of bytes, 0 if none, -1 if lost
//-------------------------------------------------------------------------------------------------
int ai_ready(int path)
{
    int size;

    if (path == 0) return (int)q9_ready(0);
    if (received_used < received_size) return received_size - received_used;
    if (!connected()) return -1;
    size = (int)recv(peer, received, sizeof received, MSG_DONTWAIT);
    received_used = 0;
    received_size = size > 0 ? size : 0;
    if (size > 0) return size;
    if (size < 0 && errno == EAGAIN) return 0;
    (void)q9_close((uint32_t)peer);
    peer = -1;
    return -1;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_lost
// Description: Tell whether the connection has ended.
// Parameter:   void                                    no parameter
// Return:      int                                     1 if there is no connection
//-------------------------------------------------------------------------------------------------
int ai_lost(void)
{
    return peer < 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_read
// Description: Read from the terminal or the channel.
// Parameter:   int path                                path
//              char *data                              receives the bytes
//              int size                                most bytes to read
// Return:      int                                     bytes read, -1 on error
//-------------------------------------------------------------------------------------------------
int ai_read(int path, char *data, int size)
{
    int count;

    if (path == 0) return (int)q9_read(0, data, (uint32_t)size);
    count = ai_ready(path);
    if (count <= 0) return count;
    if (count > size) count = size;
    memcpy(data, received + received_used, (size_t)count);
    received_used += count;
    return count;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_write
// Description: Send to the bridge. After a lost connection the bridge gets time to return.
// Parameter:   int path                                channel
//              const char *data                        bytes to send
//              int size                                number of bytes
// Return:      int                                     number of bytes, -1 on error
//-------------------------------------------------------------------------------------------------
int ai_write(int path, const char *data, int size)
{
    int done = 0;
    int waited = 0;

    (void)path;
    (void)ai_ready(peer < 0 ? 1 : peer);        // notices a connection that has ended
    while (!connected()) {
        if (waited >= RETRY_TICKS || q9_sleep(POLL_TICKS) < 0) return -1;
        waited += POLL_TICKS;
    }
    while (done < size) {
        int count = size - done > CHUNK ? CHUNK : size - done;
        count = (int)send(peer, data + done, (size_t)count, 0);
        if (count <= 0) return -1;
        done += count;
    }
    return done;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_close
// Description: End the connection in order and stop listening.
// Parameter:   int path                                channel
// Return:      int                                     0
//-------------------------------------------------------------------------------------------------
int ai_close(int path)
{
    (void)path;
    if (peer >= 0) { (void)shutdown(peer, SHUT_WR); (void)q9_close((uint32_t)peer); }
    if (listener >= 0) (void)q9_close((uint32_t)listener);
    peer = listener = -1;
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_raw
// Description: Switch the terminal to single keys without echo.
// Parameter:   struct q9a_scf_path_options *saved      receives the settings to restore
// Return:      int                                     0 on success, -1 if it is no terminal
//-------------------------------------------------------------------------------------------------
int ai_raw(struct q9a_scf_path_options *saved)
{
    struct q9a_scf_path_options raw;

    memset(saved, 0, sizeof *saved);
    if (q9_getopt(0, (char *)saved) < 0) return -1;
    raw = *saved;
    raw.pd_echo = raw.pd_intr = raw.pd_quit = 0;
    return q9_setopt(0, (char *)&raw) < 0 ? -1 : 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_restore
// Description: Restore the terminal. The channel has no settings.
// Parameter:   int path                                path
//              struct q9a_scf_path_options *saved      settings from ai_raw
// Return:      int                                     0 on success, -1 on error
//-------------------------------------------------------------------------------------------------
int ai_restore(int path, struct q9a_scf_path_options *saved)
{
    if (path != 0 || !saved->pd_optsize) return 0;
    return q9_setopt(0, (char *)saved) < 0 ? -1 : 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_fopen
// Description: Open a file like fopen and leave the reason of a failure in errno.
// Parameter:   const char *name                        file
//              const char *mode                        "r" or "w"
// Return:      FILE *                                  file, NULL on error
//-------------------------------------------------------------------------------------------------
FILE *ai_fopen(const char *name, const char *mode)
{
    FILE *file = fopen(name, mode);
    path_id path;

    if (file != NULL) return file;
    errno = (int)_os_open(name, *mode == 'r' ? FAM_READ : FAM_WRITE, &path);
    if (errno == 0) (void)_os_close(path);
    return NULL;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_change_dir
// Description: Change the working directory of q9ai and of the commands it starts.
// Parameter:   const char *name                        directory
// Return:      int                                     0 on success, -1 on error with errno set
//-------------------------------------------------------------------------------------------------
int ai_change_dir(const char *name)
{
    error_code error = _os_chgdir(name, FAM_READ);

    if (!error) return 0;
    errno = (int)error;
    return -1;
}

//-------------------------------------------------------------------------------------------------
// Function:    ai_run
// Description: Run a shell command with its output in a file. It finds no input, so that it
//              cannot take the keys of the user.
// Parameter:   const char *command                     command line
//              const char *output                      file for output and error messages
// Return:      int                                     exit status, or an OS error
//-------------------------------------------------------------------------------------------------
int ai_run(const char *command, const char *output)
{
    int saved[STANDARD_PATHS];
    uint32_t status = 0;
    int32_t error = 0;
    int32_t child;
    int32_t ended;
    int path;

    (void)ai_flush();
    path = (int)q9_create(NO_INPUT, Q9_WRITE, S_IREAD | S_IWRITE);
    if (path < 0) return -path;
    (void)q9_close((uint32_t)path);
    for (path = 0; path < STANDARD_PATHS; ++path) {
        saved[path] = (int)q9_dup((uint32_t)path);
        if (saved[path] < 0) {
            int32_t failed = saved[path];
            while (--path >= 0) (void)q9_close((uint32_t)saved[path]);
            return -failed;
        }
    }
    for (path = 0; path < STANDARD_PATHS; ++path) (void)q9_close((uint32_t)path);
    // The lowest free path is used: 0, 1 and 2 in this order.
    if ((error = q9_open(NO_INPUT, Q9_READ)) == 0 &&
        (error = q9_create(output, Q9_WRITE, S_IREAD | S_IWRITE)) == 1) error = q9_dup(1);
    if (error == STANDARD_PATHS - 1) {
        child = q9_fork_load(SHELL, command, q9_strlen(command) + 1U, STANDARD_PATHS);
        error = child < 0 ? child : 0;
        while (child >= 0 && (ended = q9_wait(&status)) != child)
            if (ended < 0) { error = ended; break; }
    } else if (error >= 0) {
        error = -(int32_t)Q9_ERR_NOTRDY;
    }
    for (path = 0; path < STANDARD_PATHS; ++path) {
        (void)q9_close((uint32_t)path);
        (void)q9_dup((uint32_t)saved[path]);
    }
    for (path = 0; path < STANDARD_PATHS; ++path) (void)q9_close((uint32_t)saved[path]);
    (void)remove(NO_INPUT);
    return error < 0 ? -error : (int)(status & 0xffffU);
}
