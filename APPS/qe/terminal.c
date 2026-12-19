/* glibc hides setenv under -std=c11; GCC 14 makes the implicit declaration an error. */
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif
#include "terminal.h"
#include <string.h>
#if defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME
#include <stdlib.h>
#include <stdio.h>
#include <modes.h>
#include <scf.h>
#include <sg_codes.h>
#include <signal.h>
static scf_path_opts saved_opts;
static int have_opts;
static int term_rows = 24;
static int term_cols = 80;
static unsigned char pending_input[4096];
static int pending_count;
static int pending_pos;

static int input_byte(void)
{
    unsigned char ch = 0;
    u_int32 count = 1;
    if (_os_read(0, &ch, &count) || count != 1) return -1;
    return (int)ch;
}

static int refill_input(void)
{
    u_int32 ready = 0;
    u_int32 count;
    pending_pos = 0;
    pending_count = 0;
    if (_os_gs_ready(0, &ready) == 0 && ready > 1) {
        count = ready > (u_int32)sizeof(pending_input) ? (u_int32)sizeof(pending_input) : ready;
        if (_os_read(0, pending_input, &count) == 0 && count > 0) {
            pending_count = (int)count;
            return pending_input[pending_pos++];
        }
    }
    return input_byte();
}

static void detect_size(void)
{
    u_int32 ready = 0;
    u_int32 tick;
    int tries, ch, rows = 0, cols = 0, i, digits;
    if (_os_gs_ready(0, &ready) == 0 && ready) return;
    printf("\0337\033[999;999H\033[6n\0338");
    fflush(stdout);
    for (tries = 0; tries < 30 && pending_count < 64; tries++) {
        ready = 0;
        if (_os_gs_ready(0, &ready) == 0 && ready) {
            ch = input_byte();
            if (ch < 0) break;
            pending_input[pending_count++] = (unsigned char)ch;
            if (ch == 'R') break;
        } else {
            tick = 1;
            _os_sleep(&tick);
        }
    }
    if (pending_count < 6 || pending_input[0] != 27 || pending_input[1] != '[') return;
    i = 2; digits = 0;
    while (i < pending_count && pending_input[i] >= '0' && pending_input[i] <= '9') {
        rows = rows * 10 + pending_input[i++] - '0';
        if (rows > 300) return;
        digits++;
    }
    if (!digits || i >= pending_count || pending_input[i++] != ';') return;
    digits = 0;
    while (i < pending_count && pending_input[i] >= '0' && pending_input[i] <= '9') {
        cols = cols * 10 + pending_input[i++] - '0';
        if (cols > 400) return;
        digits++;
    }
    if (!digits || i + 1 != pending_count || pending_input[i] != 'R' || rows < 3 || cols < 10) return;
    term_rows = rows;
    term_cols = cols;
    pending_count = 0;
}

static int dimension(const char *text, int minimum, int maximum, int fallback)
{
    int value = 0;
    if (!text || !*text) return fallback;
    while (*text) {
        if (*text < '0' || *text > '9') return fallback;
        value = value * 10 + (*text++ - '0');
        if (value > maximum) return fallback;
    }
    return value >= minimum ? value : fallback;
}

int term_open(void)
{
    scf_path_opts opt;
    have_opts = 0;
    if (_os_gs_popt(0, &saved_opts) == 0) {
        memcpy(&opt, &saved_opts, sizeof(opt));
        opt.pd_echo = 0;
        opt.pd_alf = 0;
        opt.pd_pause = 0;
        opt.pd_eofch = 0;
        opt.pd_intr = 0;
        opt.pd_quit = 0;
        opt.pd_case = 0;
        if (_os_ss_popt(0, &opt) == 0) have_opts = 1;
    }
    term_rows = dimension(getenv("TERMROWS"), 3, 300, 24);
    term_cols = dimension(getenv("TERMCOLS"), 10, 400, 80);
    detect_size();
    return 0;
}
int term_close(void) { return have_opts ? (_os_ss_popt(0, &saved_opts) ? -1 : 0) : 0; }
int term_read(void)
{
    if (pending_pos < pending_count) return pending_input[pending_pos++];
    return refill_input();
}
int term_ready(void)
{
    u_int32 ready = 0;
    if (pending_pos < pending_count) return 1;
    return _os_gs_ready(0, &ready) == 0 && ready > 0;
}
int term_read_timeout(int ms)
{
    int tries = ms / 10, t;
    if (tries < 3) tries = 3;
    if (pending_pos < pending_count) return pending_input[pending_pos++];
    for (t = 0; t < tries; t++) {
        u_int32 ready = 0, tick = 1;
        if (_os_gs_ready(0, &ready) == 0 && ready > 0) return refill_input();
        _os_sleep(&tick);
    }
    return -2;
}
void term_size(int *rows, int *cols) { *rows = term_rows; *cols = term_cols; }
void term_refresh_size(void)
{
    if (pending_pos < pending_count) return;
    pending_pos = 0;
    pending_count = 0;
    detect_size();
}
int file_missing(const char *name)
{
    path_id path = 0;
    error_code error = _os_open(name, FAM_READ, &path);
    if (!error) _os_close(path);
    return error == 216;
}
#elif defined(Q9_OS9) && defined(__Q9_ARM64__)
#include <stdlib.h>
#include <stdio.h>
extern int q9a_svc4_iipi(int code, int a, int b, void *c, int d);
extern unsigned int _os_open(const char *name, unsigned int mode, unsigned int *path);
extern unsigned int _os_close(unsigned int path);
extern unsigned int _os_read(unsigned int path, void *buf, unsigned int *count);
extern unsigned int _os_sleep(unsigned int *ticks);
#define Q9A_I_GETSTT_C  0x8d
#define Q9A_I_SETSTT_C  0x8e
#define Q9A_SS_PATHOPT_C 0
#define Q9A_SS_READY_C  1
#define Q9A_SS_WSIZE_C  0x5749
#define Q9A_POPT_SIZE   560
static unsigned char saved_popt[Q9A_POPT_SIZE];
static int have_popt;
static int term_rows = 24;
static int term_cols = 80;
static unsigned char pending_input[16384];
static int pending_count;
static int pending_pos;

static int q9a_ready(unsigned int *out)
{
    int n = q9a_svc4_iipi(Q9A_I_GETSTT_C, 0, Q9A_SS_READY_C, (void *)0, 0);
    if (n < 0) { *out = 0; return -n; }
    *out = (unsigned int)n;
    return 0;
}

static int input_byte(void)
{
    unsigned char ch = 0;
    unsigned int count = 1;
    if (_os_read(0, (void *)&ch, &count) || count != 1) return -1;
    return (int)ch;
}

static int refill_input(void)
{
    unsigned int ready = 0, count;
    pending_pos = 0;
    pending_count = 0;
    if (q9a_ready(&ready) == 0 && ready > 1) {
        count = ready > (unsigned int)sizeof(pending_input) ? (unsigned int)sizeof(pending_input) : ready;
        if (_os_read(0, (void *)pending_input, &count) == 0 && count > 0) {
            pending_count = (int)count;
            return pending_input[pending_pos++];
        }
    }
    return input_byte();
}

static void detect_size(void)
{
    unsigned int ready = 0, tick;
    int tries, ch, rows = 0, cols = 0, i, digits;
    if (q9a_ready(&ready) == 0 && ready) return;
    printf("\0337\033[999;999H\033[6n\0338");
    fflush(stdout);
    for (tries = 0; tries < 30 && pending_count < 64; tries++) {
        ready = 0;
        if (q9a_ready(&ready) == 0 && ready) {
            ch = input_byte();
            if (ch < 0) break;
            pending_input[pending_count++] = (unsigned char)ch;
            if (ch == 'R') break;
        } else {
            tick = 1;
            _os_sleep(&tick);
        }
    }
    if (pending_count < 6 || pending_input[0] != 27 || pending_input[1] != '[') return;
    i = 2; digits = 0;
    while (i < pending_count && pending_input[i] >= '0' && pending_input[i] <= '9') {
        rows = rows * 10 + pending_input[i++] - '0';
        if (rows > 300) return;
        digits++;
    }
    if (!digits || i >= pending_count || pending_input[i++] != ';') return;
    digits = 0;
    while (i < pending_count && pending_input[i] >= '0' && pending_input[i] <= '9') {
        cols = cols * 10 + pending_input[i++] - '0';
        if (cols > 400) return;
        digits++;
    }
    if (!digits || i + 1 != pending_count || pending_input[i] != 'R' || rows < 3 || cols < 10) return;
    term_rows = rows;
    term_cols = cols;
    pending_count = 0;
}

static int window_size(void)
{
    int grid = q9a_svc4_iipi(Q9A_I_GETSTT_C, 0, Q9A_SS_WSIZE_C, (void *)0, 0);
    int r, c;
    if (grid <= 0) return 0;
    c = grid & 0xffff;
    r = (grid >> 16) & 0xffff;
    if (r < 3 || r > 300 || c < 10 || c > 400) return 0;
    term_rows = r;
    term_cols = c;
    return 1;
}

static int dimension(const char *text, int minimum, int maximum, int fallback)
{
    int value = 0;
    if (!text || !*text) return fallback;
    while (*text) {
        if (*text < '0' || *text > '9') return fallback;
        value = value * 10 + (*text++ - '0');
        if (value > maximum) return fallback;
    }
    return value >= minimum ? value : fallback;
}

int term_open(void)
{
    unsigned char opt[Q9A_POPT_SIZE];
    have_popt = 0;
    if (q9a_svc4_iipi(Q9A_I_GETSTT_C, 0, Q9A_SS_PATHOPT_C, (void *)saved_popt, Q9A_POPT_SIZE) >= 0) {
        memcpy(opt, saved_popt, Q9A_POPT_SIZE);
        opt[521] = 0; /* pd_eofch */
        opt[525] = 0; /* pd_case */
        opt[528] = 0; /* pd_echo */
        opt[529] = 0; /* pd_alf */
        opt[530] = 0; /* pd_pause */
        opt[536] = 0; /* pd_intr */
        opt[537] = 0; /* pd_quit */
        if (q9a_svc4_iipi(Q9A_I_SETSTT_C, 0, Q9A_SS_PATHOPT_C, (void *)opt, Q9A_POPT_SIZE) >= 0) {
            have_popt = 1;
        }
    }
    term_rows = dimension(getenv("TERMROWS"), 3, 300, 24);
    term_cols = dimension(getenv("TERMCOLS"), 10, 400, 80);
    if (!window_size()) detect_size();
    return 0;
}
int term_close(void)
{
    if (!have_popt) return 0;
    return q9a_svc4_iipi(Q9A_I_SETSTT_C, 0, Q9A_SS_PATHOPT_C, (void *)saved_popt, Q9A_POPT_SIZE) < 0 ? -1 : 0;
}
int term_read(void)
{
    if (pending_pos < pending_count) return pending_input[pending_pos++];
    return refill_input();
}
int term_ready(void)
{
    unsigned int ready = 0;
    if (pending_pos < pending_count) return 1;
    return q9a_ready(&ready) == 0 && ready > 0;
}
int term_read_timeout(int ms)
{
    int tries = ms / 10, t;
    if (tries < 3) tries = 3;
    if (pending_pos < pending_count) return pending_input[pending_pos++];
    for (t = 0; t < tries; t++) {
        unsigned int ready = 0, tick = 1;
        if (q9a_ready(&ready) == 0 && ready > 0) return refill_input();
        _os_sleep(&tick);
    }
    return -2;
}
void term_size(int *rows, int *cols) { *rows = term_rows; *cols = term_cols; }
void term_refresh_size(void)
{
    if (pending_pos < pending_count) return;
    pending_pos = 0;
    pending_count = 0;
    if (!window_size()) detect_size();
}
int file_missing(const char *name)
{
    unsigned int path = 0;
    unsigned int error = _os_open(name, 1, &path);
    if (!error) _os_close(path);
    return error == 216;
}
#elif defined(Q9_OS9)
#include <stdlib.h>
#include <stdio.h>
extern int _os_getstat(int, int, char *);
extern int _os_setstat(int, int, char *);
extern int _os_read(int, char *, int *);
extern int _os_open(const char *, int, unsigned short *);
extern int _os_close(int);
extern int _os_gs_ready(int, unsigned long *);
extern int _q9_sleep(unsigned long *);
extern char **_q9_envvec(void);
#define QE_SS_WSIZE 0x5749 /* Q9A_SS_WSIZE: columns low half, rows high half */
#define QE_ENV_MAX  64     /* environment slots of qclib (vsect: 65) */
static char saved[128];
static int term_rows = 24;
static int term_cols = 80;
static unsigned char pending_input[16384];
static int pending_count;
static int pending_pos;

static int input_byte(void)
{
    unsigned char ch;
    int count = 1;
    if (_os_read(0, (char *)&ch, &count) || count != 1) return -1;
    return ch;
}

static int refill_input(void)
{
    unsigned long ready = 0;
    int count;
    pending_pos = 0;
    pending_count = 0;
    if (_os_gs_ready(0, &ready) == 0 && ready > 1) {
        count = ready > (unsigned long)sizeof(pending_input) ? (int)sizeof(pending_input) : (int)ready;
        if (_os_read(0, (char *)pending_input, &count) == 0 && count > 0) {
            pending_count = count;
            return pending_input[pending_pos++];
        }
    }
    return input_byte();
}

/* Probe only at startup; retain all input if the response is not a DSR. */
static void detect_size(void)
{
    unsigned long ready = 0;
    unsigned long tick;
    int tries;
    int ch;
    int rows = 0;
    int cols = 0;
    int i;
    int digits;
    if (_os_gs_ready(0, &ready) == 0 && ready) return;
    printf("\0337\033[999;999H\033[6n\0338");
    fflush(stdout);
    for (tries = 0; tries < 30 && pending_count < 64; tries++) {
        ready = 0;
        if (_os_gs_ready(0, &ready) == 0 && ready) {
            ch = input_byte();
            if (ch < 0) break;
            pending_input[pending_count++] = (unsigned char)ch;
            if (ch == 'R') break;
        } else {
            tick = 1;
            _q9_sleep(&tick);
        }
    }
    if (pending_count < 6 || pending_input[0] != 27 || pending_input[1] != '[') return;
    i = 2; digits = 0;
    while (i < pending_count && pending_input[i] >= '0' && pending_input[i] <= '9') {
        rows = rows * 10 + pending_input[i++] - '0';
        if (rows > 300) return;
        digits++;
    }
    if (!digits || i >= pending_count || pending_input[i++] != ';') return;
    digits = 0;
    while (i < pending_count && pending_input[i] >= '0' && pending_input[i] <= '9') {
        cols = cols * 10 + pending_input[i++] - '0';
        if (cols > 400) return;
        digits++;
    }
    if (!digits || i + 1 != pending_count || pending_input[i] != 'R' || rows < 3 || cols < 10) return;
    term_rows = rows;
    term_cols = cols;
    pending_count = 0;
}

/* Window size from the driver (Q9 window manager); serial consoles reject it. */
static int window_size(void)
{
    unsigned long grid = 0;
    int rows;
    int cols;
    if (_os_getstat(0, QE_SS_WSIZE, (char *)&grid) || !grid) return 0;
    cols = (int)(grid & 0xffffUL);
    rows = (int)((grid >> 16) & 0xffffUL);
    if (rows < 3 || rows > 300 || cols < 10 || cols > 400) return 0;
    term_rows = rows;
    term_cols = cols;
    return 1;
}

static char env_rows[24];
static char env_cols[24];

static void env_format(char *out, const char *name, int value)
{
    char digits[8];
    int n = 0;
    while (*name) *out++ = *name++;
    do { digits[n++] = (char)('0' + value % 10); value /= 10; } while (value && n < 7);
    while (n) *out++ = digits[--n];
    *out = 0;
}

/* Replace or add NAME=value in this process's environment (inherited by children). */
static void env_put(char *entry, int namelen)
{
    char **v = _q9_envvec();
    int i;
    if (!v) return;
    for (i = 0; i < QE_ENV_MAX && v[i]; i++) {
        if (strncmp(v[i], entry, (size_t)namelen) == 0) { v[i] = entry; return; }
    }
    if (i < QE_ENV_MAX) { v[i] = entry; v[i + 1] = 0; }
}

static void publish_size(void)
{
    env_format(env_rows, "TERMROWS=", term_rows);
    env_format(env_cols, "TERMCOLS=", term_cols);
    env_put(env_rows, 9);
    env_put(env_cols, 9);
}

static int dimension(const char *text, int minimum, int maximum, int fallback)
{
    int value = 0;
    if (!text || !*text) return fallback;
    while (*text) {
        if (*text < '0' || *text > '9') return fallback;
        value = value * 10 + (*text++ - '0');
        if (value > maximum) return fallback;
    }
    return value >= minimum ? value : fallback;
}
int term_open(void)
{
    char opt[128];
    if (_os_getstat(0, 0, saved) || saved[0]) return -1;
    memcpy(opt, saved, sizeof(opt));
    opt[1] = 0;
    opt[4] = 0;
    opt[7] = 0;
    opt[12] = 0; /* end-of-file character must not consume Escape */
    opt[15] = 0;
    opt[16] = 0;
    opt[17] = 0;
    opt[24] = 0;
    opt[25] = 0;
    term_rows = dimension(getenv("TERMROWS"), 3, 300, 24);
    term_cols = dimension(getenv("TERMCOLS"), 10, 400, 80);
    if (_os_setstat(0, 0, opt)) return -1;
    /* Order: driver window size, terminal DSR reply, TERMROWS/TERMCOLS, 80x24. */
    if (!window_size()) detect_size();
    publish_size();
    return 0;
}
int term_close(void) { return _os_setstat(0, 0, saved) ? -1 : 0; }
int term_read(void)
{
    if (pending_pos < pending_count) return pending_input[pending_pos++];
    return refill_input();
}
int term_ready(void)
{
    unsigned long ready = 0;
    if (pending_pos < pending_count) return 1;
    return _os_gs_ready(0, &ready) == 0 && ready > 0;
}
int term_read_timeout(int ms)
{
    int tries = ms / 10;
    int t;
    if (tries < 3) tries = 3;
    if (pending_pos < pending_count) return pending_input[pending_pos++];
    for (t = 0; t < tries; t++) {
        unsigned long ready = 0;
        unsigned long tick = 1;
        if (_os_gs_ready(0, &ready) == 0 && ready > 0) return refill_input();
        _q9_sleep(&tick);
    }
    return -2;
}
void term_size(int *rows, int *cols) { *rows = term_rows; *cols = term_cols; }
void term_refresh_size(void)
{
    if (pending_pos < pending_count) return;
    pending_pos = 0;
    pending_count = 0;
    if (!window_size()) detect_size();
    publish_size();
}
int file_missing(const char *name)
{
    unsigned short path = 0;
    int error = _os_open(name, 1, &path);
    if (!error) _os_close(path);
    return error == 216;
}
#else
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/select.h>
static struct termios saved;
static unsigned char posix_buf[16384];
static int posix_count;
static int posix_pos;
int file_missing(const char *name) { (void)name; return errno == ENOENT; }
int term_open(void)
{
    struct termios opt;
    if (tcgetattr(0, &saved)) return -1;
    opt = saved;
    opt.c_iflag &= (tcflag_t)~(BRKINT | ICRNL | INPCK | ISTRIP | IXON | IXOFF);
    opt.c_lflag &= (tcflag_t)~(ECHO | ICANON | IEXTEN | ISIG);
    opt.c_cc[VMIN] = 1;
    opt.c_cc[VTIME] = 0;
    return tcsetattr(0, TCSANOW, &opt);
}
int term_close(void) { return tcsetattr(0, TCSANOW, &saved); }
static int posix_refill(void)
{
    ssize_t n;
    posix_pos = 0;
    posix_count = 0;
    n = read(0, posix_buf, sizeof(posix_buf));
    if (n <= 0) return -1;
    posix_count = (int)n;
    return posix_buf[posix_pos++];
}
int term_read(void)
{
    if (posix_pos < posix_count) return posix_buf[posix_pos++];
    return posix_refill();
}
int term_ready(void)
{
    fd_set fds;
    struct timeval tv;
    if (posix_pos < posix_count) return 1;
    FD_ZERO(&fds);
    FD_SET(0, &fds);
    tv.tv_sec = 0;
    tv.tv_usec = 0;
    return select(1, &fds, (fd_set *)0, (fd_set *)0, &tv) > 0;
}
int term_read_timeout(int ms)
{
    fd_set fds;
    struct timeval tv;
    if (posix_pos < posix_count) return posix_buf[posix_pos++];
    FD_ZERO(&fds);
    FD_SET(0, &fds);
    tv.tv_sec = ms / 1000;
    tv.tv_usec = (ms % 1000) * 1000;
    if (select(1, &fds, (fd_set *)0, (fd_set *)0, &tv) <= 0) return -2;
    return posix_refill();
}
void term_size(int *rows, int *cols)
{
    struct winsize size;
    *rows = 24; *cols = 80;
    if (ioctl(1, TIOCGWINSZ, &size) == 0) {
        if (size.ws_row) *rows = size.ws_row;
        if (size.ws_col) *cols = size.ws_col;
    }
}
void term_refresh_size(void)
{
    int r = 24, c = 80;
    char rb[16], cb[16];
    term_size(&r, &c);
    sprintf(rb, "%d", r);
    sprintf(cb, "%d", c);
    setenv("TERMROWS", rb, 1);
    setenv("TERMCOLS", cb, 1);
}
#endif
