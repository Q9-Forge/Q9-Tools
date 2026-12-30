/*
 * File:        q9ai.c
 *
 * Description: Terminal-unabhaengige KI-Konsole fuer OS-9/68k mit:
 *              - VT100/ANSI Split-Terminal (Default):
 *                  Oben  = Gemeinsame OS-9-Shell (Du & Claude arbeiten live!)
 *                  Unten = KI-Chat + [y/N/a] AI-Gate
 *                  TAB wechselt den Fokus zwischen Shell und KI-Chat.
 *              - Plain-Modus (-p): klassischer Zeilenmodus ohne ANSI.
 *              - Einzeiler-Modus: q9ai <frage>
 *              - Single-Connection AI-Gate ueber /x8 (EXEC, READ, WRITE).
 * Owner:       afoe / ida
 * Version:     0.31
 *
 * Build on OS-9/68k:
 *   cc -o=2 -t=/r0 q9ai.c -f=/dd/CMDS/q9ai
 *
 * Usage:
 *   q9ai                       (Split-Terminal 80x24)
 *   q9ai -r 34 -c 100          (Split-Terminal in Wunschgroesse)
 *   q9ai -p                    (Plain-Modus ohne ANSI)
 *   q9ai -d /x8                (anderes AI-Device)
 *   q9ai Was macht mdir        (direkte Einzelfrage)
 *
 * 64-Bit-Systeme (Pi 400, x86-64): Der AI-Kanal ist eine TCP-Verbindung, die
 * die Bridge zu q9ai aufbaut; -d nennt den Port. Siehe q9ai_native.c.
 *
 * Edition History:
 *   26-12-30  0.31  TCP-Kanal der 64-Bit-Systeme, UTF-8 in Ein- und Ausgabe (cla)
 */

#ifdef __Q9_NATIVE64__
#include "q9ai_native.h"
#define AI_DEV_DEFAULT  "2099"
#define GATE_OUT_FILE   "/dd/q9ai.out"
#define LINK_LOST()     ai_lost()
#define TEXT_CHAR(c)    ((c) >= 32 && (c) != 127)
#else
#include <stdio.h>
#include <errno.h>
#include <sgstat.h>

#define AI_DEV_DEFAULT  "/x8"
#define GATE_OUT_FILE   "/r0/q9ai.out"
#define LINK_LOST()     0
#define TEXT_CHAR(c)    ((c) >= 32 && (c) <= 126)
#endif

/* Folgebyte eines UTF-8-Zeichens: belegt keine eigene Spalte */
#define FOLLOW_BYTE(c)  (((c) & 0xC0) == 0x80)
#define EOT_CHAR        0x04
#define ENQ_CHAR        0x05
#define ACK_CHAR        0x06
#define NAK_CHAR        0x15
#define LINE_MAX        256
#define GATE_MAX_BYTES  16384

#define PANE_HIST       64
#define PANE_MAX_COL    132

/* ANSI/VT100 Escape-Sequenzen (ESC = 0x1B) */
#define ESC             "\033"

typedef struct {
    char lines[PANE_HIST][PANE_MAX_COL];
    int  head;     /* Index der aktuellen (untersten) Schreibzeile */
    int  count;    /* Anzahl gueltiger Zeilen (1..PANE_HIST)       */
    int  col;      /* Schreibspalte in der aktuellen Zeile         */
} Pane;

static Pane g_sh_pane;
static Pane g_ai_pane;

static int  g_split      = 1;     /* 1 = Split-Terminal, 0 = Plain-Modus */
static int  g_rows       = 24;
static int  g_cols       = 80;
static int  g_split_row  = 13;    /* Zeile des mittleren Trennbalkens    */
static int  g_focus      = 1;     /* 0 = Oben (Shell), 1 = Unten (AI)    */
static int  g_gate_auto  = 0;     /* 0 = [y/N/a] fragen, 1 = auto        */

static char g_sh_input[LINE_MAX];
static int  g_sh_len = 0;
static char g_ai_input[LINE_MAX];
static int  g_ai_len = 0;

static char g_gate_prompt[LINE_MAX];
static int  g_in_gate_prompt = 0;

/* ------------------------------------------------------------------ */
/* Pane-Ringbuffer (fuer Split-Terminal)                              */
/* ------------------------------------------------------------------ */
static void pane_init(p)
Pane *p;
{
    int i;
    for (i = 0; i < PANE_HIST; i++) p->lines[i][0] = '\0';
    p->head  = 0;
    p->count = 1;
    p->col   = 0;
}

static void pane_newline(p)
Pane *p;
{
    p->lines[p->head][p->col] = '\0';
    p->head = (p->head + 1) % PANE_HIST;
    p->lines[p->head][0] = '\0';
    p->col = 0;
    if (p->count < PANE_HIST) p->count++;
}

static void pane_putc(p, ch)
Pane *p;
char ch;
{
    int maxc;
    maxc = g_cols - 1;
    if (maxc > PANE_MAX_COL - 1) maxc = PANE_MAX_COL - 1;
    if (maxc < 20) maxc = 20;

    if (ch == '\r' || ch == '\n') {
        pane_newline(p);
        return;
    }
    if (ch == '\t') {
        do {
            pane_putc(p, ' ');
        } while ((p->col & 3) != 0);
        return;
    }
    if (!TEXT_CHAR((unsigned char)ch)) return;

    if (p->col >= maxc && (!FOLLOW_BYTE(ch) || p->col >= PANE_MAX_COL - 1)) {
        pane_newline(p);
    }
    p->lines[p->head][p->col++] = ch;
    p->lines[p->head][p->col]   = '\0';
}

static void pane_puts(p, s)
Pane *p;
char *s;
{
    while (*s) {
        pane_putc(p, *s++);
    }
}

/* ------------------------------------------------------------------ */
/* VT100/ANSI Split-Screen Renderer                                   */
/* ------------------------------------------------------------------ */
static void ansi_goto(row, col)
int row, col;
{
    printf("%s[%d;%dH", ESC, row, col);
}

static void draw_bar(row, active, left_txt, right_txt)
int row, active;
char *left_txt, *right_txt;
{
    char bar[PANE_MAX_COL];
    int i, llen, rlen, pos, w;

    w = g_cols;
    if (w > PANE_MAX_COL - 1) w = PANE_MAX_COL - 1;
    for (i = 0; i < w; i++) bar[i] = ' ';
    bar[w] = '\0';

    llen = strlen(left_txt);
    for (i = 0; i < llen && i + 1 < w; i++) bar[i + 1] = left_txt[i];

    rlen = strlen(right_txt);
    pos = w - rlen - 1;
    if (pos > llen + 2) {
        for (i = 0; i < rlen && pos + i < w; i++) bar[pos + i] = right_txt[i];
    }

    ansi_goto(row, 1);
    if (active) {
        printf("%s[1;30;46m%s%s[0m", ESC, bar, ESC); /* Schwarz auf Cyan (aktiv) */
    } else {
        printf("%s[37;44m%s%s[0m", ESC, bar, ESC);   /* Weiss auf Blau (inaktiv) */
    }
}

static void draw_pane_area(p, top_row, vis_rows)
Pane *p;
int top_row, vis_rows;
{
    int i, idx, start_off, n_show;

    n_show = (p->count < vis_rows) ? p->count : vis_rows;
    start_off = n_show - 1;

    for (i = 0; i < vis_rows; i++) {
        ansi_goto(top_row + i, 1);
        if (i < n_show) {
            idx = (p->head - (start_off - i) + PANE_HIST) % PANE_HIST;
            printf("%s%s[K", p->lines[idx], ESC);
        } else {
            printf("%s[K", ESC);
        }
    }
}

/* Anfang des sichtbaren Teils einer Eingabe, nie mitten in einem Zeichen */
static int visible_from(s, len, max_show)
char *s;
int len, max_show;
{
    int offset;

    offset = (len > max_show) ? (len - max_show) : 0;
    while (FOLLOW_BYTE(s[offset])) offset++;
    return offset;
}

/* Anzahl der Spalten eines Textes */
static int text_width(s)
char *s;
{
    int n;

    for (n = 0; *s; s++) if (!FOLLOW_BYTE(*s)) n++;
    return n;
}

static void draw_input_lines()
{
    int sh_in_row, ai_in_row, max_show, offset, cpos;

    sh_in_row = g_split_row - 1;
    ai_in_row = g_rows;

    /* Obere Shell-Eingabezeile */
    ansi_goto(sh_in_row, 1);
    max_show = g_cols - 4;
    if (max_show < 10) max_show = 10;
    offset = visible_from(g_sh_input, g_sh_len, max_show);
    if (g_focus == 0 && !g_in_gate_prompt) {
        printf("%s[1;32m$ %s[0m%s%s[K", ESC, ESC, g_sh_input + offset, ESC);
    } else {
        printf("$ %s%s[K", g_sh_input + offset, ESC);
    }

    /* Untere AI-Eingabezeile (oder Gate-Prompt) */
    ansi_goto(ai_in_row, 1);
    if (g_in_gate_prompt) {
        printf("%s[1;33m%s%s[0m%s[K", ESC, g_gate_prompt, ESC, ESC);
    } else {
        max_show = g_cols - 6;
        if (max_show < 10) max_show = 10;
        offset = visible_from(g_ai_input, g_ai_len, max_show);
        if (g_focus == 1) {
            printf("%s[1;36mYou> %s[0m%s%s[K", ESC, ESC, g_ai_input + offset, ESC);
        } else {
            printf("You> %s%s[K", g_ai_input + offset, ESC);
        }
    }

    /* Cursor an aktive Position setzen */
    if (g_in_gate_prompt) {
        cpos = strlen(g_gate_prompt) + 1;
        if (cpos > g_cols) cpos = g_cols;
        ansi_goto(ai_in_row, cpos);
    } else if (g_focus == 0) {
        max_show = g_cols - 4;
        cpos = 3 + text_width(g_sh_input + visible_from(g_sh_input, g_sh_len, max_show));
        ansi_goto(sh_in_row, cpos);
    } else {
        max_show = g_cols - 6;
        cpos = 6 + text_width(g_ai_input + visible_from(g_ai_input, g_ai_len, max_show));
        ansi_goto(ai_in_row, cpos);
    }
    fflush(stdout);
}

static void draw_bars()
{
    char ai_hdr[64];
    sprintf(ai_hdr, "Q9-AI CHAT (Gate: %s)", g_gate_auto ? "AUTO" : "ASK");
    draw_bar(1, (g_focus == 0 && !g_in_gate_prompt),
             "OS-9 SHELL (Du & Claude)", "[TAB: Wechsel | Ctrl-L: Redraw]");
    draw_bar(g_split_row, (g_focus == 1 || g_in_gate_prompt),
             ai_hdr, "[/help | /gate auto | /quit]");
}

static void redraw_shell_pane()
{
    int vis;
    vis = g_split_row - 3;
    if (vis < 1) vis = 1;
    draw_pane_area(&g_sh_pane, 2, vis);
    draw_input_lines();
}

static void redraw_ai_pane()
{
    int vis;
    vis = g_rows - g_split_row - 2;
    if (vis < 1) vis = 1;
    draw_pane_area(&g_ai_pane, g_split_row + 1, vis);
    draw_input_lines();
}

static void redraw_all()
{
    printf("%s[2J", ESC);
    draw_bars();
    redraw_shell_pane();
    redraw_ai_pane();
}

/* ------------------------------------------------------------------ */
/* Raw-Terminal & AI-Kanal (/x8)                                      */
/* ------------------------------------------------------------------ */
static int set_fd_raw(fd, sg_save)
int fd;
struct sgbuf *sg_save;
{
#ifdef __Q9_NATIVE64__
    return ai_raw(sg_save);
#else
    struct sgbuf sg;

    if (_gs_opt(fd, sg_save) < 0) return -1;
    sg = *sg_save;
    sg.sg_echo   = 0;
    sg.sg_alf    = 0;
    sg.sg_nulls  = 0;
    sg.sg_pause  = 0;
    sg.sg_bspch  = 0;
    sg.sg_dlnch  = 0;
    sg.sg_eorch  = 0;
    sg.sg_eofch  = 0;
    sg.sg_rlnch  = 0;
    sg.sg_dulnch = 0;
    sg.sg_psch   = 0;
    sg.sg_kbich  = 0;
    sg.sg_kbach  = 0;
    sg.sg_xon    = 0;
    sg.sg_xoff   = 0;
    _ss_opt(fd, &sg);
    return 0;
#endif
}

static int ai_open_raw(devname, sg_save)
char *devname;
struct sgbuf *sg_save;
{
#ifdef __Q9_NATIVE64__
    return ai_listen(devname);
#else
    int fd;
    char junk;

    fd = open(devname, 3); /* read + write */
    if (fd < 0) return -1;

    if (set_fd_raw(fd, sg_save) < 0) {
        close(fd);
        return -1;
    }
    while (_gs_rdy(fd) > 0) {
        if (read(fd, &junk, 1) != 1) break;
    }
    return fd;
#endif
}

static int ai_read_byte(fd, out_ch, max_ticks)
int fd;
unsigned char *out_ch;
int max_ticks;
{
    char c;
    int idle;

    idle = 0;
    for (;;) {
        if (_gs_rdy(fd) > 0) {
            if (read(fd, &c, 1) == 1) {
                *out_ch = (unsigned char)c;
                return 1;
            }
        }
        if (LINK_LOST()) return 0;
        tsleep(2);
        idle += 2;
        if (max_ticks > 0 && idle >= max_ticks) return 0;
    }
}

static void ai_send_line(fd, s)
int fd;
char *s;
{
    int len;
    char nl;

    len = strlen(s);
    if (len > 0) write(fd, s, len);
    nl = '\n';
    write(fd, &nl, 1);
}

static void ai_send_gate_reply(fd, status_byte, text)
int fd;
unsigned char status_byte;
char *text;
{
    char b;
    int len;

    b = (char)status_byte;
    write(fd, &b, 1);
    if (text != NULL) {
        len = strlen(text);
        if (len > 0) write(fd, text, len);
    }
    b = (char)EOT_CHAR;
    write(fd, &b, 1);
}

static void ai_send_file_reply(fd, path)
int fd;
char *path;
{
    FILE *fp;
    char buf[128];
    char b;
    int n, total;

    fp = fopen(path, "r");
    if (fp == NULL) {
        sprintf(buf, "Kann Datei nicht oeffnen: %s (Error #%d)\n", path, errno);
        ai_send_gate_reply(fd, NAK_CHAR, buf);
        return;
    }
    b = (char)ACK_CHAR;
    write(fd, &b, 1);
    total = 0;
    while (total < GATE_MAX_BYTES) {
        n = fread(buf, 1, sizeof(buf), fp);
        if (n <= 0) break;
        write(fd, buf, n);
        total += n;
    }
    fclose(fp);
    b = (char)EOT_CHAR;
    write(fd, &b, 1);
}

/* Fuehrt einen OS-9-Befehl aus und speichert die Ausgabe in GATE_OUT_FILE.
 * Im Split-Modus wird die Ausgabe direkt im oberen Shell-Bereich angezeigt.
 */
static int exec_to_shell_pane(cmd, show_in_pane)
char *cmd;
int show_in_pane;
{
#ifndef __Q9_NATIVE64__
    char shcmd[LINE_MAX + 64];
#endif
    char buf[128];
    char *p;
    FILE *fp;
    int rc, n, i;

    while (*cmd == ' ' || *cmd == '\t') cmd++;
    if (*cmd == '!') {
        cmd++;
        while (*cmd == ' ' || *cmd == '\t') cmd++;
    }
    if (*cmd == '\0') return 0;

    if (show_in_pane && g_split) {
        pane_puts(&g_sh_pane, "$ ");
        pane_puts(&g_sh_pane, cmd);
        pane_newline(&g_sh_pane);
        redraw_shell_pane();
    }

    /* chd / cd direkt im q9ai-Prozess ausfuehren, damit CWD erhalten bleibt */
    if (strncmp(cmd, "chd ", 4) == 0 || strncmp(cmd, "cd ", 3) == 0) {
        p = (cmd[1] == 'h') ? cmd + 4 : cmd + 3;
        while (*p == ' ' || *p == '\t') p++;
        if (chdir(p) == 0) {
            sprintf(buf, "[CWD -> %s]\n", p);
        } else {
            sprintf(buf, "[chd fehlgeschlagen: %s (Error #%d)]\n", p, errno);
        }
        fp = fopen(GATE_OUT_FILE, "w");
        if (fp != NULL) {
            fputs(buf, fp);
            fclose(fp);
        }
        if (g_split) {
            pane_puts(&g_sh_pane, buf);
            redraw_shell_pane();
        } else if (show_in_pane) {
            printf("%s", buf);
        }
        return 0;
    }

    unlink(GATE_OUT_FILE);
#ifdef __Q9_NATIVE64__
    rc = ai_run(cmd, GATE_OUT_FILE);
#else
    sprintf(shcmd, "%s >>>%s", cmd, GATE_OUT_FILE);
    rc = system(shcmd);
#endif

    if (g_split) {
        fp = fopen(GATE_OUT_FILE, "r");
        if (fp != NULL) {
            while ((n = fread(buf, 1, sizeof(buf) - 1, fp)) > 0) {
                for (i = 0; i < n; i++) pane_putc(&g_sh_pane, buf[i]);
            }
            fclose(fp);
            if (g_sh_pane.col > 0) pane_newline(&g_sh_pane);
        } else if (rc != 0) {
            sprintf(buf, "[Exit=%d]\n", rc);
            pane_puts(&g_sh_pane, buf);
        }
        redraw_shell_pane();
    } else if (show_in_pane) {
        fp = fopen(GATE_OUT_FILE, "r");
        if (fp != NULL) {
            while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
                fwrite(buf, 1, n, stdout);
            }
            fclose(fp);
            fflush(stdout);
        }
    }
    return rc;
}

static int ask_gate_approval(label, arg)
char *label;
char *arg;
{
    char ans[32];
    char ch;

    if (g_gate_auto) {
        if (g_split) {
            pane_puts(&g_ai_pane, "[Gate auto] ");
            pane_puts(&g_ai_pane, label);
            pane_puts(&g_ai_pane, ": ");
            pane_puts(&g_ai_pane, arg);
            pane_newline(&g_ai_pane);
            redraw_ai_pane();
        } else {
            printf("\n[AI-Gate auto] %s: %s\n", label, arg);
            fflush(stdout);
        }
        return 1;
    }

    if (g_split) {
        sprintf(g_gate_prompt, "[Gate] %s: %.40s [y/N/a]: ", label, arg);
        g_in_gate_prompt = 1;
        draw_bars();
        draw_input_lines();
        /* Einzelne Taste ohne Enter von raw stdin lesen */
        ch = 'n';
        for (;;) {
            if (_gs_rdy(0) > 0 && read(0, &ch, 1) == 1) break;
            if (LINK_LOST()) break;
            tsleep(2);
        }
        g_in_gate_prompt = 0;
        if (ch == 'a' || ch == 'A') {
            g_gate_auto = 1;
            draw_bars();
            draw_input_lines();
            return 1;
        }
        draw_bars();
        draw_input_lines();
        if (ch == 'y' || ch == 'Y' || ch == 'j' || ch == 'J') return 1;
        return 0;
    }

    printf("\n[AI-Gate] %s: %s\n", label, arg);
    printf("[AI-Gate] Erlauben? [y=Ja / N=Nein / a=Alle]: ");
    fflush(stdout);
    if (fgets(ans, sizeof(ans), stdin) == NULL) return 0;
    if (ans[0] == 'a' || ans[0] == 'A') {
        g_gate_auto = 1;
        return 1;
    }
    if (ans[0] == 'y' || ans[0] == 'Y' || ans[0] == 'j' || ans[0] == 'J') {
        return 1;
    }
    return 0;
}

static void handle_gate_request(fd)
int fd;
{
    char hdr[LINE_MAX];
    char msg[128];
    char cbuf[128];
    unsigned char ch;
    int hlen, approved, rc, bytes_written, n;
    FILE *fp, *src, *dst;

    hlen = 0;
    for (;;) {
        if (!ai_read_byte(fd, &ch, 3000)) {
            ai_send_gate_reply(fd, NAK_CHAR, "Gate-Header Timeout\n");
            return;
        }
        if (ch == '\r' || ch == '\n' || ch == EOT_CHAR) break;
        if (hlen < LINE_MAX - 1) hdr[hlen++] = (char)ch;
    }
    hdr[hlen] = '\0';

    if (strncmp(hdr, "EXEC ", 5) == 0) {
        if (ch != EOT_CHAR) {
            while (ai_read_byte(fd, &ch, 500) && ch != EOT_CHAR) ;
        }
        approved = ask_gate_approval("Shell !", hdr + 5);
        if (!approved) {
            if (g_split) {
                pane_puts(&g_ai_pane, "[Gate] Abgelehnt.\n");
                redraw_ai_pane();
            } else {
                printf("[AI-Gate] Abgelehnt.\n");
            }
            ai_send_gate_reply(fd, NAK_CHAR, "Vom Nutzer abgelehnt.\n");
            return;
        }
        rc = exec_to_shell_pane(hdr + 5, 1);
        fp = fopen(GATE_OUT_FILE, "r");
        if (fp != NULL) {
            fclose(fp);
            ai_send_file_reply(fd, GATE_OUT_FILE);
            unlink(GATE_OUT_FILE);
        } else {
            sprintf(msg, "[Befehl beendet, Exit=%d, keine Ausgabe]\n", rc);
            ai_send_gate_reply(fd, ACK_CHAR, msg);
        }
        return;
    }

    if (strncmp(hdr, "READ ", 5) == 0) {
        if (ch != EOT_CHAR) {
            while (ai_read_byte(fd, &ch, 500) && ch != EOT_CHAR) ;
        }
        approved = ask_gate_approval("Lesen", hdr + 5);
        if (!approved) {
            if (g_split) {
                pane_puts(&g_ai_pane, "[Gate] Abgelehnt.\n");
                redraw_ai_pane();
            } else {
                printf("[AI-Gate] Abgelehnt.\n");
            }
            ai_send_gate_reply(fd, NAK_CHAR, "Vom Nutzer abgelehnt.\n");
            return;
        }
        if (g_split) {
            pane_puts(&g_sh_pane, "[AI READ] ");
            pane_puts(&g_sh_pane, hdr + 5);
            pane_newline(&g_sh_pane);
            redraw_shell_pane();
        }
        ai_send_file_reply(fd, hdr + 5);
        return;
    }

    if (strncmp(hdr, "WRITE ", 6) == 0) {
        unlink(GATE_OUT_FILE);
        fp = fopen(GATE_OUT_FILE, "w");
        bytes_written = 0;
        if (ch != EOT_CHAR) {
            while (ai_read_byte(fd, &ch, 3000)) {
                if (ch == EOT_CHAR) break;
                if (fp != NULL) {
                    putc((int)ch, fp);
                    bytes_written++;
                }
            }
        }
        if (fp != NULL) fclose(fp);

        sprintf(msg, "%s (%d B)", hdr + 6, bytes_written);
        approved = ask_gate_approval("Schreiben", msg);
        if (!approved) {
            unlink(GATE_OUT_FILE);
            if (g_split) {
                pane_puts(&g_ai_pane, "[Gate] Abgelehnt.\n");
                redraw_ai_pane();
            } else {
                printf("[AI-Gate] Abgelehnt.\n");
            }
            ai_send_gate_reply(fd, NAK_CHAR, "Vom Nutzer abgelehnt.\n");
            return;
        }
        src = fopen(GATE_OUT_FILE, "r");
        dst = fopen(hdr + 6, "w");
        if (src == NULL || dst == NULL) {
            if (src != NULL) fclose(src);
            if (dst != NULL) fclose(dst);
            unlink(GATE_OUT_FILE);
            sprintf(msg, "Kann Ziel nicht schreiben: %s (Error #%d)\n", hdr + 6, errno);
            ai_send_gate_reply(fd, NAK_CHAR, msg);
            return;
        }
        while ((n = fread(cbuf, 1, sizeof(cbuf), src)) > 0) {
            fwrite(cbuf, 1, n, dst);
        }
        fclose(src);
        fclose(dst);
        unlink(GATE_OUT_FILE);
        sprintf(msg, "OK: %s geschrieben (%d Bytes)\n", hdr + 6, bytes_written);
        if (g_split) {
            pane_puts(&g_sh_pane, "[AI WRITE] ");
            pane_puts(&g_sh_pane, msg);
            redraw_shell_pane();
        } else {
            printf("[AI-Gate] %s", msg);
            fflush(stdout);
        }
        ai_send_gate_reply(fd, ACK_CHAR, msg);
        return;
    }

    if (ch != EOT_CHAR) {
        while (ai_read_byte(fd, &ch, 500) && ch != EOT_CHAR) ;
    }
    ai_send_gate_reply(fd, NAK_CHAR, "Unbekannte Gate-Operation\n");
}

static int ai_read_reply(fd, max_idle_ticks)
int fd;
int max_idle_ticks;
{
    char ch;
    int idle, got_any;

    if (max_idle_ticks <= 0) max_idle_ticks = 18000;
    idle = 0;

    for (;;) {
        got_any = 0;
        while (_gs_rdy(fd) > 0) {
            if (read(fd, &ch, 1) != 1) break;
            got_any = 1;
            idle = 0;
            if ((unsigned char)ch == EOT_CHAR) {
                if (g_split) {
                    if (g_ai_pane.col > 0) pane_newline(&g_ai_pane);
                    redraw_ai_pane();
                } else {
                    fflush(stdout);
                }
                return 1;
            }
            if ((unsigned char)ch == ENQ_CHAR) {
                if (g_split) redraw_ai_pane();
                else fflush(stdout);
                handle_gate_request(fd);
                break;
            }
            if (g_split) {
                pane_putc(&g_ai_pane, ch);
            } else {
                putchar(ch);
            }
        }
        if (got_any) {
            if (g_split) redraw_ai_pane();
            else fflush(stdout);
            continue;
        }
        tsleep(2);
        idle += 2;
        if (LINK_LOST() || idle >= max_idle_ticks) {
            if (g_split) redraw_ai_pane();
            else fflush(stdout);
            return 0;
        }
    }
}

static void strip_eol(s)
char *s;
{
    int len;
    len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

/* ------------------------------------------------------------------ */
/* Split-Terminal Hauptschleife                                       */
/* ------------------------------------------------------------------ */
static void run_split_loop(ai_fd)
int ai_fd;
{
    struct sgbuf sg_in_orig;
    char ch;
    char line[LINE_MAX];
    int quit;

    g_split_row = (g_rows / 2) + 1;
    if (g_split_row < 6) g_split_row = 6;
    if (g_split_row > g_rows - 6) g_split_row = g_rows - 6;

    pane_init(&g_sh_pane);
    pane_init(&g_ai_pane);
    g_sh_input[0] = '\0'; g_sh_len = 0;
    g_ai_input[0] = '\0'; g_ai_len = 0;
    g_focus = 1; /* Startfokus im AI-Chat */

    set_fd_raw(0, &sg_in_orig);

    pane_puts(&g_sh_pane, "Shared OS-9 Shell bereit. TAB wechselt zwischen Shell & KI.\n");
    redraw_all();

    ai_send_line(ai_fd, "/hello");
    if (!ai_read_reply(ai_fd, 300)) {
        pane_puts(&g_ai_pane, "[Hinweis: AI-Bridge antwortet noch nicht]\n");
        redraw_ai_pane();
    }

    quit = 0;
    while (!quit) {
        if (_gs_rdy(0) <= 0) {
            tsleep(2);
            continue;
        }
        if (read(0, &ch, 1) != 1) break;

        if (ch == 0x09) { /* TAB: Bereich wechseln */
            g_focus = 1 - g_focus;
            draw_bars();
            draw_input_lines();
            continue;
        }
        if (ch == 0x0C) { /* Ctrl-L: Neu zeichnen */
            redraw_all();
            continue;
        }
        if (ch == 0x03) { /* Ctrl-C: Beenden */
            break;
        }
        if (ch == 0x15) { /* Ctrl-U: Eingabezeile leeren */
            if (g_focus == 0) { g_sh_len = 0; g_sh_input[0] = '\0'; }
            else              { g_ai_len = 0; g_ai_input[0] = '\0'; }
            draw_input_lines();
            continue;
        }
        if (ch == 0x08 || ch == 0x7F) { /* Backspace / DEL */
            if (g_focus == 0 && g_sh_len > 0) {
                while (g_sh_len > 1 && FOLLOW_BYTE(g_sh_input[g_sh_len - 1])) g_sh_len--;
                g_sh_input[--g_sh_len] = '\0';
                draw_input_lines();
            } else if (g_focus == 1 && g_ai_len > 0) {
                while (g_ai_len > 1 && FOLLOW_BYTE(g_ai_input[g_ai_len - 1])) g_ai_len--;
                g_ai_input[--g_ai_len] = '\0';
                draw_input_lines();
            }
            continue;
        }
        if (ch == '\r' || ch == '\n') {
            if (g_focus == 0) {
                strcpy(line, g_sh_input);
                g_sh_len = 0; g_sh_input[0] = '\0';
                draw_input_lines();
                if (line[0] == '\0') continue;
                if (strcmp(line, "exit") == 0 || strcmp(line, "quit") == 0 ||
                    strcmp(line, "/quit") == 0) {
                    quit = 1;
                    break;
                }
                exec_to_shell_pane(line, 1);
            } else {
                strcpy(line, g_ai_input);
                g_ai_len = 0; g_ai_input[0] = '\0';
                draw_input_lines();
                if (line[0] == '\0') continue;

                if (line[0] == '!') {
                    exec_to_shell_pane(line + 1, 1);
                    continue;
                }
                if (strcmp(line, "/quit") == 0 || strcmp(line, "/exit") == 0 ||
                    strcmp(line, "quit") == 0 || strcmp(line, "exit") == 0) {
                    quit = 1;
                    break;
                }
                if (strncmp(line, "/gate ", 6) == 0) {
                    if (strcmp(line + 6, "auto") == 0) {
                        g_gate_auto = 1;
                        pane_puts(&g_ai_pane, "[AI-Gate: AUTO]\n");
                    } else {
                        g_gate_auto = 0;
                        pane_puts(&g_ai_pane, "[AI-Gate: ASK]\n");
                    }
                    draw_bars();
                    redraw_ai_pane();
                    continue;
                }

                pane_puts(&g_ai_pane, "You> ");
                pane_puts(&g_ai_pane, line);
                pane_newline(&g_ai_pane);
                pane_puts(&g_ai_pane, "AI> ");
                redraw_ai_pane();

                ai_send_line(ai_fd, line);
                if (!ai_read_reply(ai_fd, 18000)) {
                    pane_puts(&g_ai_pane, "\n[Timeout: Keine Antwort von AI-Bridge.]\n");
                    redraw_ai_pane();
                }
            }
            continue;
        }
        if (TEXT_CHAR((unsigned char)ch)) {
            if (g_focus == 0) {
                if (g_sh_len < LINE_MAX - 2) {
                    g_sh_input[g_sh_len++] = ch;
                    g_sh_input[g_sh_len]   = '\0';
                    draw_input_lines();
                }
            } else {
                if (g_ai_len < LINE_MAX - 2) {
                    g_ai_input[g_ai_len++] = ch;
                    g_ai_input[g_ai_len]   = '\0';
                    draw_input_lines();
                }
            }
        }
    }

    _ss_opt(0, &sg_in_orig);
    printf("%s[0m%s[2J%s[1;1HQ9-AI Split-Terminal beendet.\n", ESC, ESC, ESC);
    fflush(stdout);
}

main(argc, argv)
int argc;
char *argv[];
{
    char *dev;
    struct sgbuf sg_orig;
    int fd, i, arg_start;
    char line[LINE_MAX];
    int oneshot;

    dev = AI_DEV_DEFAULT;
    g_split = 1;
    g_rows  = 24;
    g_cols  = 80;
    arg_start = 1;

    if (argc > 1 && strcmp(argv[1], "-?") == 0) {
        printf("Syntax: q9ai [-p] [-r rows] [-c columns] [-d %s] [question]\n",
               AI_DEV_DEFAULT);
        printf("Function: talk to an AI on another computer\n");
        fflush(stdout);
        exit(0);
    }
    while (arg_start < argc && argv[arg_start][0] == '-') {
        if (strcmp(argv[arg_start], "-p") == 0) {
            g_split = 0;
            arg_start++;
        } else if (strcmp(argv[arg_start], "-s") == 0) {
            g_split = 1;
            arg_start++;
        } else if (strcmp(argv[arg_start], "-d") == 0 && arg_start + 1 < argc) {
            dev = argv[arg_start + 1];
            arg_start += 2;
        } else if (strcmp(argv[arg_start], "-r") == 0 && arg_start + 1 < argc) {
            g_rows = atoi(argv[arg_start + 1]);
            if (g_rows < 14) g_rows = 14;
            if (g_rows > 60) g_rows = 60;
            arg_start += 2;
        } else if (strcmp(argv[arg_start], "-c") == 0 && arg_start + 1 < argc) {
            g_cols = atoi(argv[arg_start + 1]);
            if (g_cols < 40) g_cols = 40;
            if (g_cols > PANE_MAX_COL - 1) g_cols = PANE_MAX_COL - 1;
            arg_start += 2;
        } else {
            break;
        }
    }

    fd = ai_open_raw(dev, &sg_orig);
    if (fd < 0) {
#ifdef __Q9_NATIVE64__
        exit(1);        /* bereits gemeldet */
#endif
        fprintf(stderr, "q9ai: kann %s nicht oeffnen (Error #%d).\n", dev, errno);
        fprintf(stderr, "Hinweis: Laeuft noch tsmon auf %s?\n", dev);
        exit(errno ? errno : 1);
    }

    oneshot = (arg_start < argc);

    if (oneshot) {
        g_split = 0;
        line[0] = '\0';
        for (i = arg_start; i < argc; i++) {
            if (i > arg_start) strcat(line, " ");
            if (strlen(line) + strlen(argv[i]) + 2 < LINE_MAX) {
                strcat(line, argv[i]);
            }
        }
        ai_send_line(fd, line);
        if (!ai_read_reply(fd, 18000)) {
            fprintf(stderr, "\n[Timeout: Keine Antwort von AI-Bridge auf %s]\n", dev);
        }
    } else if (g_split) {
        run_split_loop(fd);
    } else {
        printf("============================================================\n");
        printf("  Q9-AI Konsole (%s) | !cmd Shell | /help | /quit\n", dev);
        printf("============================================================\n");
        fflush(stdout);

        ai_send_line(fd, "/hello");
        if (!ai_read_reply(fd, 300)) {
            printf("[Hinweis: AI-Bridge antwortet noch nicht auf %s]\n", dev);
        }
        printf("\n");

        for (;;) {
            printf("You> ");
            fflush(stdout);
            if (fgets(line, LINE_MAX, stdin) == NULL) break;
            strip_eol(line);
            if (line[0] == '\0') continue;

            if (line[0] == '!') {
                exec_to_shell_pane(line + 1, 1);
                continue;
            }
            if (strcmp(line, "/quit") == 0 || strcmp(line, "/exit") == 0 ||
                strcmp(line, "quit") == 0 || strcmp(line, "exit") == 0) {
                break;
            }
            if (strncmp(line, "/gate ", 6) == 0) {
                if (strcmp(line + 6, "auto") == 0) {
                    g_gate_auto = 1;
                    printf("[AI-Gate: AUTO (ohne Nachfrage)]\n\n");
                } else {
                    g_gate_auto = 0;
                    printf("[AI-Gate: ASK (mit [y/N/a]-Nachfrage)]\n\n");
                }
                continue;
            }

            printf("\nAI> ");
            fflush(stdout);
            ai_send_line(fd, line);
            if (!ai_read_reply(fd, 18000)) {
                printf("\n[Timeout: Keine Antwort von AI-Bridge.]\n");
            }
            printf("\n");
        }
        printf("Q9-AI beendet.\n");
    }

    unlink(GATE_OUT_FILE);
    _ss_opt(fd, &sg_orig);
    close(fd);
    exit(0);
}
