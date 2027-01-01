/* qe: a small line-oriented editor for ANSI terminals. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "terminal.h"
#include "syntax.h"
#include "config.h"

typedef struct { char *data; size_t len, cap; int eol; } Line;
static int syntax_mode;
static int color_open, color_idx;
static int macro_open, macro_idx, macro_top, macro_edit_mode, macro_edit_is_new, macro_field;
static int macro_ed_scope;
static size_t macro_name_cur, macro_body_cur;
static int macro_body_top;
static char macro_ed_name[MACRO_NAME_MAX];
static char macro_ed_body[MACRO_BODY_MAX];
static char macro_menu_label_buf[40];
static char macro_status_msg[64];

static void macro_unescape(const char *src, char *dst, size_t cap)
{
    size_t j = 0;
    while (*src && j + 1 < cap) {
        if (src[0] == '\\' && src[1] == 'n') { dst[j++] = '\n'; src += 2; }
        else if (src[0] == '\\' && src[1] == 't') { dst[j++] = '\t'; src += 2; }
        else if (src[0] == '\\' && src[1] == '\\') { dst[j++] = '\\'; src += 2; }
        else { dst[j++] = *src++; }
    }
    dst[j] = 0;
}
static void macro_escape(const char *src, char *dst, size_t cap)
{
    size_t j = 0;
    while (*src && j + 1 < cap) {
        if (*src == '\n') {
            if (j + 2 >= cap) break;
            dst[j++] = '\\'; dst[j++] = 'n';
        } else if (*src == '\t') {
            if (j + 2 >= cap) break;
            dst[j++] = '\\'; dst[j++] = 't';
        } else if (*src == '\\') {
            if (j + 2 >= cap) break;
            dst[j++] = '\\'; dst[j++] = '\\';
        } else {
            dst[j++] = *src;
        }
        src++;
    }
    dst[j] = 0;
}
static unsigned char line_toks[4096];
static char export_msg[64];
static const char *theme_syn(int tok)
{
    switch (tok) {
    case TOK_KEYWORD: return config_ansi(CLR_SYN_KW);
    case TOK_TYPE:    return config_ansi(CLR_SYN_TYPE);
    case TOK_STRING:  return config_ansi(CLR_SYN_STR);
    case TOK_NUMBER:  return config_ansi(CLR_SYN_NUM);
    case TOK_COMMENT: return config_ansi(CLR_SYN_COM);
    case TOK_PREPROC: return config_ansi(CLR_SYN_PRE);
    default:          return "";
    }
}
static int palette_color(int i)
{
    static const int pal[32] = {
        -1,  16, 234, 236, 244, 252, 254, 231,
        17,  24,  31,  33,  39,  45,  87, 117,
        22,  28,  40,  48,  82, 114, 156, 190,
        52,  94, 130, 172, 180, 214, 220, 229
    };
    return pal[((i % 32) + 32) % 32];
}
static int palette_next(int cur, int dir)
{
    int i, best = 0;
    for (i = 0; i < 32; i++) {
        if (palette_color(i) == cur) { best = i; break; }
    }
    return palette_color(best + dir);
}
static Line *lines;
static size_t count, capacity, row, col, top, left, prev_row, drawn_top;
/* Line ends: 1 LF, 2 CR LF, 3 CR. A new file gets the one of the system. Q9 text files use CR. */
#if (defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME) || defined(Q9_OS9)
#define NEW_FILE_EOL 3
#else
#define NEW_FILE_EOL 1
#endif
static int rows = 24, cols = 80, insert = 1, modified, default_eol = NEW_FILE_EOL, show_numbers;
static int lang_de, menu_open, menu_idx, menu_item;
static int find_mode, find_hl;
static char find_buf[128];
static char find_msg[48];
static size_t find_len;
static int wrap_width, wrap_mode;
static char wrap_buf[16];
static size_t wrap_len;

#define UNDO_MAX 64
typedef struct {
    size_t sr, old_cnt, new_cnt;
    size_t b_row, b_col, a_row, a_col;
    Line *old_lines;
    Line *new_lines;
} UndoStep;
static UndoStep undo_buf[UNDO_MAX];
static int undo_pos, undo_top;
static int undo_rec_active;
static size_t undo_rec_sr, undo_rec_old_cnt, undo_rec_b_row, undo_rec_b_col;
static Line *undo_rec_old_lines;
static int sel_active; /* 0 = none, 1 = stream, 2 = block */
static int sel_sticky; /* 1 = actively dragging with arrows */
static int sel_pinned; /* 1 = frozen selection, stays while cursor moves */
#define UTF8_MAX 4
static int unread_key = -1; /* key that ended an incomplete character */
static size_t sel_row, sel_col, sel_vcol, blk_vcol;
static size_t sel_erow, sel_ecol, sel_evcol;
static void sync_vcol(void);
static char *clip_data;
static size_t clip_len, clip_cap;
static int clip_block;
static int mouse_btn, mouse_x, mouse_y, mouse_release, sb_dragging;
static const char *filename;
static const char *message = "";
static unsigned char file_buffer[512];
static size_t file_pos, file_len;
static char out_buf[2048];
static size_t out_len;

static void out_flush(void)
{
    if (out_len) {
        fwrite(out_buf, 1, out_len, stdout);
        out_len = 0;
    }
}
static void out_char(char c)
{
    if (out_len >= sizeof(out_buf)) out_flush();
    out_buf[out_len++] = c;
}
static void out_str(const char *s)
{
    while (*s) out_char(*s++);
}

static int file_byte(FILE *f)
{
    if (file_pos == file_len) {
        file_len = fread(file_buffer, 1, sizeof(file_buffer), f);
        file_pos = 0;
        if (!file_len) return EOF;
    }
    return file_buffer[file_pos++];
}

static int reserve_line(Line *l, size_t needed)
{
    char *p;
    size_t n = l->cap != 0 ? l->cap : 32;
    if (needed <= l->cap) return 1;
    while (n < needed) { if (n > (size_t)-1 / 2) return 0; n *= 2; }
    p = (char *)realloc(l->data, n);
    if (!p) return 0;
    l->data = p; l->cap = n;
    return 1;
}
static int add_line(size_t at)
{
    Line *p;
    size_t n;
    if (count == capacity) {
        n = capacity != 0 ? capacity * 2 : 32;
        if (n < capacity || n > (size_t)-1 / sizeof(Line)) return 0;
        p = (Line *)realloc((char *)lines, n * sizeof(Line));
        if (!p) return 0;
        lines = p; capacity = n;
    }
    memmove((char *)(lines + at + 1), (char *)(lines + at), (count - at) * sizeof(Line));
    memset((char *)(lines + at), 0, sizeof(Line));
    count++;
    return 1;
}
static int load_file(void)
{
    FILE *f;
    int c, next, pending = -1, seen_eol = 0;
    Line *l;
    file_pos = 0; file_len = 0;
    if (!add_line(0)) return 0;
    f = fopen(filename, "rb");
    if (!f) {
        if (file_missing(filename)) { message = "New file"; return 1; }
        message = "Cannot open file"; return 0;
    }
    for (;;) {
        if (pending >= 0) { c = pending; pending = -1; }
        else c = file_byte(f);
        if (c == EOF) break;
        if (c == 0) { message = "Binary file (NUL byte)"; fclose(f); return 0; }
        l = &lines[count - 1];
        if (c == '\r' || c == '\n') {
            int eol = c == '\n' ? 1 : 3;
            if (c == '\r') {
                next = file_byte(f);
                if (next == '\n') eol = 2;
                else if (next != EOF) pending = next;
            }
            l->eol = eol;
            if (!seen_eol) { default_eol = eol; seen_eol = 1; }
            if (!add_line(count)) { fclose(f); return 0; }
        } else {
            if (!reserve_line(l, l->len + 1)) { fclose(f); return 0; }
            l->data[l->len++] = (char)c;
        }
    }
    if (ferror(f)) { message = "Read error"; fclose(f); return 0; }
    if (fclose(f)) { message = "Close error"; return 0; }
    return 1;
}
static int save_file(void)
{
    FILE *f = fopen(filename, "wb");
    size_t i;
    int failed = 0;
    if (!f) { message = "Cannot open file for writing"; return 0; }
    for (i = 0; i < count; i++) {
        Line *l = &lines[i];
        if (l->len && fwrite(l->data, 1, l->len, f) != l->len) failed = 1;
        if ((l->eol == 2 || l->eol == 3) && fputc('\r', f) == EOF) failed = 1;
        if ((l->eol == 1 || l->eol == 2) && fputc('\n', f) == EOF) failed = 1;
    }
    if (fclose(f)) failed = 1;
    if (failed) { message = "Write failed; buffer still modified"; return 0; }
    modified = 0; message = "Saved"; return 1;
}
static int export_ansi(void)
{
    char outname[256];
    FILE *f;
    size_t i, j;
    int in_com = 0, failed = 0;
    if (strlen(filename) + 5 >= sizeof(outname)) {
        message = lang_de ? "Dateiname zu lang" : "Filename too long";
        return 0;
    }
    sprintf(outname, "%s.ans", filename);
    f = fopen(outname, "wb");
    if (!f) { message = lang_de ? "Export fehlgeschlagen" : "Export failed"; return 0; }
    for (i = 0; i < count; i++) {
        Line *l = &lines[i];
        int cur_tok = TOK_TEXT;
        in_com = syntax_highlight_line(syntax_mode, l->data, l->len, line_toks, sizeof(line_toks), in_com);
        for (j = 0; j < l->len; j++) {
            int tok = j < sizeof(line_toks) ? (int)line_toks[j] : TOK_TEXT;
            if (tok != cur_tok) {
                const char *esc = tok ? theme_syn(tok) : "\033[0m";
                if (cur_tok && tok) { if (fputs("\033[0m", f) == EOF) failed = 1; }
                if (*esc && fputs(esc, f) == EOF) failed = 1;
                cur_tok = tok;
            }
            if (fputc((unsigned char)l->data[j], f) == EOF) failed = 1;
        }
        if (cur_tok && fputs("\033[0m", f) == EOF) failed = 1;
        if ((l->eol == 2 || l->eol == 3) && fputc('\r', f) == EOF) failed = 1;
        if ((l->eol == 1 || l->eol == 2) && fputc('\n', f) == EOF) failed = 1;
    }
    if (fclose(f)) failed = 1;
    if (failed) { message = lang_de ? "Export-Schreibfehler" : "Export write failed"; return 0; }
    sprintf(export_msg, "%s -> .ans", lang_de ? "Exportiert" : "Exported");
    message = export_msg;
    return 1;
}
static int is_utf8_cont(unsigned char c)
{
    return (c & 0xc0) == 0x80;
}
/* Offsets of the characters next to an offset. Continuation bytes belong to the byte before them. */
static size_t char_next(const char *text, size_t length, size_t at)
{
    if (at < length) at++;
    while (at < length && is_utf8_cont((unsigned char)text[at])) at++;
    return at;
}
static size_t char_prev(const char *text, size_t at)
{
    if (at) at--;
    while (at && is_utf8_cont((unsigned char)text[at])) at--;
    return at;
}
static int utf8_cols(const char *s)
{
    int n = 0;
    while (*s) {
        if (!is_utf8_cont((unsigned char)*s)) n++;
        s++;
    }
    return n;
}
static void init_language(void)
{
    const char *lang = getenv("LANGUAGE");
    if (!lang || !*lang) lang = getenv("LANGDEFAULT");
    if (lang && (lang[0] == 'd' || lang[0] == 'D') && (lang[1] == 'e' || lang[1] == 'E')) {
        lang_de = 1;
    } else {
        lang_de = 0;
    }
}
#define MENU_COUNT 7
#define MENU_BOX_W 28
#define MACRO_MENU_MAX 12
static int macro_menu_indices(int *out, int max_n)
{
    int i, n = 0, total = config_macro_count();
    for (i = 0; i < total && n < max_n; i++) {
        MacroDef m;
        if (config_macro_get(i, &m)) {
            if (m.scope == MACRO_SCOPE_ALL || m.scope == syntax_mode) {
                if (out) out[n] = i;
                n++;
            }
        }
    }
    return n;
}
static const char *menu_title(int m)
{
    if (lang_de) {
        switch (m) {
        case 0: return " Datei ";
        case 1: return " Bearbeiten ";
        case 2: return " Auswahl ";
        case 3: return " Ansicht ";
        case 4: return " Syntax ";
        case 5: return " Themes ";
        case 6: return " Makros ";
        default: return "";
        }
    }
    switch (m) {
    case 0: return " File ";
    case 1: return " Edit ";
    case 2: return " Select ";
    case 3: return " View ";
    case 4: return " Syntax ";
    case 5: return " Themes ";
    case 6: return " Macros ";
    default: return "";
    }
}
static int menu_x(int m)
{
    int x = 2, i;
    for (i = 0; i < m; i++) x += utf8_cols(menu_title(i)) + 1;
    return x;
}
static int menu_item_count(int m)
{
    switch (m) {
    case 0: return 3;
    case 1: return 9;
    case 2: return 3;
    case 3: return 5;
    case 4: return 6;
    case 5: return THEME_COUNT + 1;
    case 6: return macro_menu_indices((int *)0, MACRO_MENU_MAX) + 2;
    default: return 0;
    }
}
static const char *menu_item_label(int m, int it)
{
    if (m == 4) {
        if (it == 0) return syntax_mode == SYN_OFF ? (lang_de ? "[x] Aus" : "[x] Off") : (lang_de ? "[ ] Aus" : "[ ] Off");
        if (it == 1) return syntax_mode == SYN_C ? "[x] C" : "[ ] C";
        if (it == 2) return syntax_mode == SYN_ASM ? "[x] 68k ASM" : "[ ] 68k ASM";
        if (it == 3) return syntax_mode == SYN_MD ? "[x] Markdown" : "[ ] Markdown";
        if (it == 4) {
            if (wrap_width > 0)
                sprintf(macro_menu_label_buf, "%s: %d...", lang_de ? "Umbruch" : "Wrap", wrap_width);
            else
                sprintf(macro_menu_label_buf, "%s: %s...", lang_de ? "Umbruch" : "Wrap", lang_de ? "Aus" : "Off");
            return macro_menu_label_buf;
        }
        return lang_de ? "Zeile umbrechen" : "Wrap Line";
    }
    if (m == 5) {
        if (it < THEME_COUNT) {
            sprintf(macro_menu_label_buf, "%s %s",
                    config_theme_index() == it ? "[x]" : "[ ]",
                    config_theme_name(it));
            return macro_menu_label_buf;
        }
        return lang_de ? "Farbeditor..." : "Color Editor...";
    }
    if (m == 6) {
        int idxs[MACRO_MENU_MAX];
        int n = macro_menu_indices(idxs, MACRO_MENU_MAX);
        if (it < n) {
            MacroDef md;
            if (config_macro_get(idxs[it], &md)) {
                sprintf(macro_menu_label_buf, "%.*s", 22, md.name);
                return macro_menu_label_buf;
            }
        }
        if (it == n) return lang_de ? "Auswahl als Makro..." : "Selection as Macro...";
        return lang_de ? "Makro-Editor..." : "Macro Editor...";
    }
    if (lang_de) {
        if (m == 0) {
            if (it == 0) return "Speichern";
            if (it == 1) return "Als ANSI export.";
            return "Beenden";
        }
        if (m == 1) {
            if (it == 0) return "R\xc3\xbc" "ckg\xc3\xa4" "ngig";
            if (it == 1) return "Wiederholen";
            if (it == 2) return "Kopieren";
            if (it == 3) return "Ausschneiden";
            if (it == 4) return "Einf\xc3\xbc" "gen";
            if (it == 5) return "Alles markieren";
            if (it == 6) return "Suchen";
            if (it == 7) return "Weitersuchen";
            return insert ? "[ ] \xc3\x9c" "berschreiben" : "[x] \xc3\x9c" "berschreiben";
        }
        if (m == 2) {
            if (it == 0) return "Text markieren";
            if (it == 1) return "Block / Zeilen";
            return "Auswahl aufheben";
        }
        if (it == 0) return show_numbers ? "[x] Zeilennummern" : "[ ] Zeilennummern";
        if (it == 1) return "Seite hoch";
        if (it == 2) return "Seite runter";
        if (it == 3) return "Neu zeichnen / Gr\xc3\xb6" "\xc3\x9f" "e";
        return "Sprache: DE -> EN";
    }
    if (m == 0) {
        if (it == 0) return "Save";
        if (it == 1) return "Export ANSI";
        return "Quit";
    }
    if (m == 1) {
        if (it == 0) return "Undo";
        if (it == 1) return "Redo";
        if (it == 2) return "Copy";
        if (it == 3) return "Cut";
        if (it == 4) return "Paste";
        if (it == 5) return "Select All";
        if (it == 6) return "Find";
        if (it == 7) return "Find Next";
        return insert ? "[ ] Overwrite" : "[x] Overwrite";
    }
    if (m == 2) {
        if (it == 0) return "Stream Select";
        if (it == 1) return "Block / Lines";
        return "Clear Selection";
    }
    if (it == 0) return show_numbers ? "[x] Line Numbers" : "[ ] Line Numbers";
    if (it == 1) return "Page Up";
    if (it == 2) return "Page Down";
    if (it == 3) return "Redraw / Resize";
    return "Language: EN -> DE";
}
static const char *menu_item_shortcut(int m, int it)
{
    if (m == 0) {
        if (it == 0) return "^S";
        if (it == 1) return "";
        return "^Q";
    }
    if (m == 1) {
        if (it == 0) return "^Z";
        if (it == 1) return "^Y";
        if (it == 2) return "^C";
        if (it == 3) return "^X";
        if (it == 4) return "^V";
        if (it == 5) return "^A";
        if (it == 6) return "^F";
        if (it == 7) return "^N";
        return "^O";
    }
    if (m == 2) {
        if (it == 0) return "^E";
        if (it == 1) return "^K";
        return "";
    }
    if (m == 4 || m == 5) return "";
    if (m == 6) {
        int idxs[MACRO_MENU_MAX];
        int n = macro_menu_indices(idxs, MACRO_MENU_MAX);
        if (it < n) {
            MacroDef md;
            if (config_macro_get(idxs[it], &md)) {
                if (md.scope == MACRO_SCOPE_C) return "C";
                if (md.scope == MACRO_SCOPE_ASM) return "ASM";
                if (md.scope == MACRO_SCOPE_MD) return "MD";
                return "*";
            }
        }
        if (it == n) return "";
        return "^P";
    }
    if (it == 0) return "^L";
    if (it == 1) return "^U";
    if (it == 2) return "^D";
    if (it == 3) return "^W";
    return "";
}
static int menu_item_key(int m, int it)
{
    if (m == 0) {
        if (it == 0) return 19;
        if (it == 1) return 1034; /* export ANSI */
        return 17;
    }
    if (m == 1) {
        if (it == 0) return 26;
        if (it == 1) return 25;
        if (it == 2) return 3;
        if (it == 3) return 24;
        if (it == 4) return 22;
        if (it == 5) return 1;
        if (it == 6) return 6;
        if (it == 7) return 14;
        return 1007;
    }
    if (m == 2) {
        if (it == 0) return 5;
        if (it == 1) return 11;
        return 1031; /* clear selection */
    }
    if (m == 4) {
        if (it < 4) return 1040 + it; /* direct syntax select */
        if (it == 4) return 1048; /* set wrap width */
        return 1049; /* wrap current line */
    }
    if (m == 5) {
        if (it < THEME_COUNT) return 1050 + it; /* direct theme select */
        return 1037; /* color editor */
    }
    if (m == 6) {
        int idxs[MACRO_MENU_MAX];
        int n = macro_menu_indices(idxs, MACRO_MENU_MAX);
        if (it < n) return 2000 + idxs[it];
        if (it == n) return 1039; /* selection as macro */
        return 1038; /* macro editor */
    }
    if (it == 0) return 12;
    if (it == 1) return 21;
    if (it == 2) return 4;
    if (it == 3) return 1033; /* redraw / resize */
    return 1032; /* toggle language */
}
static void position(int r, int c);
static int gutter_width(void);
static int right_border_col(void);
static void draw_menu_bar(void)
{
    int i, used = 0, bar_w = right_border_col();
    const char *hint = menu_open ? (lang_de ? "Pfeile Enter ESC " : "Arrows Enter ESC ")
                                 : (lang_de ? "ESC Men\xc3\xbc " : "ESC Menu ");
    int hlen = utf8_cols(hint);
    position(1, 1);
    out_str(config_ansi(CLR_MENU));
    out_char(' '); used++;
    for (i = 0; i < MENU_COUNT; i++) {
        const char *t = menu_title(i);
        int w = utf8_cols(t);
        if (used + w >= bar_w) break;
        if (menu_open && i == menu_idx) out_str(config_ansi(CLR_MENU_SEL));
        out_str(t);
        if (menu_open && i == menu_idx) out_str(config_ansi(CLR_MENU));
        used += w;
        if (used < bar_w) { out_char(' '); used++; }
    }
    while (used < bar_w - hlen) { out_char(' '); used++; }
    if (used + hlen <= bar_w) { out_str(hint); used += hlen; }
    while (used < bar_w) { out_char(' '); used++; }
    out_str("\033[0m\033[K");
}
static void draw_menu_dropdown(void)
{
    int x, n, i, j, w = MENU_BOX_W;
    if (!menu_open) return;
    x = menu_x(menu_idx);
    if (x + w + 1 > cols) x = cols > w + 1 ? cols - w - 1 : 1;
    n = menu_item_count(menu_idx);
    if (rows < n + 4) return;
    position(2, x);
    out_str(config_ansi(CLR_MENU_BOX));
    out_str("\xe2\x94\x8c");
    for (j = 0; j < w - 2; j++) out_str("\xe2\x94\x80");
    out_str("\xe2\x94\x90");
    for (i = 0; i < n; i++) {
        const char *lbl = menu_item_label(menu_idx, i);
        const char *sc = menu_item_shortcut(menu_idx, i);
        int lw = utf8_cols(lbl);
        int sw = utf8_cols(sc);
        int inner = w - 4;
        int gap = inner - lw - sw;
        if (gap < 1) gap = 1;
        position(3 + i, x);
        out_str(config_ansi(CLR_MENU_BOX));
        out_str("\xe2\x94\x82");
        if (i == menu_item) out_str(config_ansi(CLR_MENU_SEL));
        out_char(' ');
        out_str(lbl);
        for (j = 0; j < gap; j++) out_char(' ');
        out_str(sc);
        out_char(' ');
        if (i == menu_item) out_str(config_ansi(CLR_MENU_BOX));
        out_str("\xe2\x94\x82");
    }
    position(3 + n, x);
    out_str(config_ansi(CLR_MENU_BOX));
    out_str("\xe2\x94\x94");
    for (j = 0; j < w - 2; j++) out_str("\xe2\x94\x80");
    out_str("\xe2\x94\x98");
    out_str("\033[0m");
}
static void draw_color_editor(void)
{
    int w = 58, h = CLR_COUNT + 4;
    int x0, y0, i, j;
    char hdr[64], info[32];
    const char *help = lang_de
        ? " \xe2\x86\x91\xe2\x86\x93:Rolle  \xe2\x86\x90\xe2\x86\x92:FG  +/-:BG  Space:Fett  T:Theme  S:Speichern "
        : " Up/Dn:Role L/R:FG +/-:BG Space:Bold T:Theme S:Save ESC ";
    if (!color_open || cols < 40 || rows < h + 2) return;
    if (w > cols - 2) w = cols - 2;
    x0 = (cols - w) / 2 + 1;
    y0 = (rows - h) / 2 + 1;
    if (y0 < 2) y0 = 2;
    sprintf(hdr, " %s [%s] ", lang_de ? "Farbeditor" : "Color Editor",
            config_theme_name(config_theme_index()));
    position(y0, x0);
    out_str(config_ansi(CLR_MENU));
    out_str("\xe2\x94\x8c"); out_str(hdr);
    for (j = utf8_cols(hdr) + 1; j < w - 1; j++) out_str("\xe2\x94\x80");
    out_str("\xe2\x94\x90");
    for (i = 0; i < CLR_COUNT; i++) {
        ColorSlot cs;
        const char *nm = config_color_name(i, lang_de);
        const char *sample = lang_de ? " Beispiel " : "  Sample  ";
        int nw = utf8_cols(nm), pad, ilen;
        config_get_slot(i, &cs);
        if (cs.fg >= 0 && cs.bg >= 0) sprintf(info, "fg:%3d bg:%3d %c", cs.fg, cs.bg, cs.bold ? 'B' : ' ');
        else if (cs.fg >= 0) sprintf(info, "fg:%3d bg: -- %c", cs.fg, cs.bold ? 'B' : ' ');
        else if (cs.bg >= 0) sprintf(info, "fg: -- bg:%3d %c", cs.bg, cs.bold ? 'B' : ' ');
        else sprintf(info, "fg: -- bg: -- %c", cs.bold ? 'B' : ' ');
        ilen = (int)strlen(info);
        position(y0 + 1 + i, x0);
        out_str(config_ansi(CLR_MENU_BOX));
        out_str("\xe2\x94\x82");
        if (i == color_idx) out_str(config_ansi(CLR_MENU_SEL));
        out_char(' '); out_str(nm);
        for (pad = 16 - nw; pad > 0; pad--) out_char(' ');
        out_str("\033[0m");
        out_str(config_ansi(i));
        out_str(sample);
        out_str("\033[0m");
        out_str(i == color_idx ? config_ansi(CLR_MENU_SEL) : config_ansi(CLR_MENU_BOX));
        out_char(' '); out_str(info);
        for (pad = w - 2 - 17 - 10 - 1 - ilen; pad > 0; pad--) out_char(' ');
        out_str(config_ansi(CLR_MENU_BOX));
        out_str("\xe2\x94\x82");
    }
    position(y0 + 1 + CLR_COUNT, x0);
    out_str(config_ansi(CLR_MENU));
    out_str("\xe2\x94\x82");
    {
        int hw = utf8_cols(help);
        if (hw <= w - 2) {
            out_str(help);
            for (j = hw; j < w - 2; j++) out_char(' ');
        } else {
            for (j = 0; j < w - 2 && help[j]; j++) out_char(help[j]);
        }
    }
    out_str("\xe2\x94\x82");
    position(y0 + 2 + CLR_COUNT, x0);
    out_str(config_ansi(CLR_MENU_BOX));
    out_str("\xe2\x94\x94");
    for (j = 0; j < w - 2; j++) out_str("\xe2\x94\x80");
    out_str("\xe2\x94\x98");
    out_str("\033[0m");
}
static void draw_box_row_text(int y, int x0, int w, const char *style, const char *text)
{
    int j, used = 0;
    position(y, x0);
    out_str(config_ansi(CLR_MENU_BOX));
    out_str("\xe2\x94\x82");
    out_str(style);
    for (j = 0; text[j] && used < w - 2; j++) {
        out_char(text[j]);
        if (!is_utf8_cont((unsigned char)text[j])) used++;
    }
    while (used < w - 2) { out_char(' '); used++; }
    out_str(config_ansi(CLR_MENU_BOX));
    out_str("\xe2\x94\x82");
}
static void draw_macro_editor(void)
{
    int w = 68, list_rows = 10, h, x0, y0, i, j, total = config_macro_count();
    char hdr[64], linebuf[128];
    if (!macro_open || cols < 44) return;
    if (w > cols - 2) w = cols - 2;
    if (macro_edit_mode) {
        int body_rows = 6;
        int cur_line = 0, cur_col = 0, ln = 0;
        size_t pos = 0, blen = strlen(macro_ed_body);
        if (macro_name_cur > strlen(macro_ed_name)) macro_name_cur = strlen(macro_ed_name);
        if (macro_body_cur > blen) macro_body_cur = blen;
        for (pos = 0; pos < macro_body_cur; pos++) {
            if (macro_ed_body[pos] == '\n') { cur_line++; cur_col = 0; }
            else if (!is_utf8_cont((unsigned char)macro_ed_body[pos])) cur_col++;
        }
        if (cur_line < macro_body_top) macro_body_top = cur_line;
        if (cur_line >= macro_body_top + body_rows) macro_body_top = cur_line - body_rows + 1;
        if (macro_body_top < 0) macro_body_top = 0;

        h = body_rows + 9;
        if (rows < h + 2) { body_rows = rows - 11; if (body_rows < 2) return; h = body_rows + 9; }
        x0 = (cols - w) / 2 + 1;
        y0 = (rows - h) / 2 + 1;
        if (y0 < 2) y0 = 2;
        sprintf(hdr, " %s ", lang_de ? (macro_edit_is_new ? "Neues Makro" : "Makro bearbeiten")
                                     : (macro_edit_is_new ? "New Macro" : "Edit Macro"));
        position(y0, x0);
        out_str(config_ansi(CLR_MENU));
        out_str("\xe2\x94\x8c"); out_str(hdr);
        for (j = utf8_cols(hdr) + 1; j < w - 1; j++) out_str("\xe2\x94\x80");
        out_str("\xe2\x94\x90");

        {
            char tmp[MACRO_NAME_MAX + 4];
            size_t nl = strlen(macro_ed_name);
            if (macro_field == 0) {
                memcpy(tmp, macro_ed_name, macro_name_cur);
                tmp[macro_name_cur] = '|';
                memcpy(tmp + macro_name_cur + 1, macro_ed_name + macro_name_cur, nl - macro_name_cur + 1);
            } else {
                strcpy(tmp, macro_ed_name);
            }
            sprintf(linebuf, " %-8s: %s", "Name", tmp);
            draw_box_row_text(y0 + 1, x0, w, macro_field == 0 ? config_ansi(CLR_MENU_SEL) : config_ansi(CLR_MENU_BOX), linebuf);
        }

        sprintf(linebuf, " %-8s: < %s >", "Syntax", config_scope_name(macro_ed_scope, lang_de));
        draw_box_row_text(y0 + 2, x0, w, macro_field == 1 ? config_ansi(CLR_MENU_SEL) : config_ansi(CLR_MENU_BOX), linebuf);

        sprintf(linebuf, " %s (%s):", lang_de ? "Inhalt" : "Body",
                lang_de ? "Enter=neue Zeile, Tab=Feld, ^S=OK" : "Enter=newline, Tab=field, ^S=OK");
        draw_box_row_text(y0 + 3, x0, w, config_ansi(CLR_MENU_BOX), linebuf);

        /* Render body_rows lines of macro_ed_body starting at macro_body_top */
        pos = 0; ln = 0;
        while (pos < blen && ln < macro_body_top) {
            if (macro_ed_body[pos++] == '\n') ln++;
        }
        for (i = 0; i < body_rows; i++) {
            int row_ln = macro_body_top + i;
            size_t ls = pos, le = pos;
            int outp = 0, avail = w - 8;
            if (avail < 10) avail = 10;
            if (ln == row_ln) {
                while (le < blen && macro_ed_body[le] != '\n') le++;
                outp = sprintf(linebuf, " %2d: ", row_ln + 1);
                {
                    size_t k, hstart = ls;
                    if (macro_field == 2 && row_ln == cur_line && cur_col >= avail - 1) {
                        int skipc = cur_col - (avail - 2);
                        while (hstart < le && skipc > 0) {
                            hstart++;
                            while (hstart < le && is_utf8_cont((unsigned char)macro_ed_body[hstart])) hstart++;
                            skipc--;
                        }
                    }
                    for (k = hstart; k <= le && outp + 4 < (int)sizeof(linebuf); k++) {
                        if (macro_field == 2 && k == macro_body_cur) linebuf[outp++] = '|';
                        if (k < le) {
                            char ch = macro_ed_body[k];
                            linebuf[outp++] = (ch == '\t') ? ' ' : ch;
                        }
                    }
                    linebuf[outp] = 0;
                }
                pos = le < blen ? le + 1 : blen;
                if (le < blen) ln++;
                else ln = row_ln + 9999;
            } else {
                linebuf[0] = 0;
            }
            draw_box_row_text(y0 + 4 + i, x0, w,
                (macro_field == 2 && row_ln == cur_line) ? config_ansi(CLR_MENU_SEL) : config_ansi(CLR_MENU_BOX),
                linebuf);
        }

        draw_box_row_text(y0 + 4 + body_rows, x0, w, config_ansi(CLR_MENU_BOX),
            " Vars: ${FILE} ${NAME} ${GUARD} ${DATE} ${TIME} ${USER} ${CURSOR}");
        draw_box_row_text(y0 + 5 + body_rows, x0, w, config_ansi(CLR_MENU_BOX),
            " Cmds: @{TOP} @{BOL} @{EOL} @{INDENT} @{COMMENT} @{UNCOMMENT} @{SAVE}");
        draw_box_row_text(y0 + 6 + body_rows, x0, w, config_ansi(CLR_MENU),
            lang_de ? " Tab:Feld  Pfeile:Cursor  Enter:Zeile  ^S:\xc3\x9c" "bernehmen  ESC:Zur\xc3\xbc" "ck "
                    : " Tab:Field  Arrows:Cursor  Enter:Newline  ^S:Accept  ESC:Cancel ");

        position(y0 + 7 + body_rows, x0);
        out_str(config_ansi(CLR_MENU_BOX));
        out_str("\xe2\x94\x94");
        for (j = 0; j < w - 2; j++) out_str("\xe2\x94\x80");
        out_str("\xe2\x94\x98");
        out_str("\033[0m");
        return;
    }
    if (rows < 16) list_rows = rows - 7;
    if (list_rows < 3) return;
    h = list_rows + 5;
    x0 = (cols - w) / 2 + 1;
    y0 = (rows - h) / 2 + 1;
    if (y0 < 2) y0 = 2;
    if (macro_idx < 0) macro_idx = 0;
    if (total > 0 && macro_idx >= total) macro_idx = total - 1;
    if (macro_idx < macro_top) macro_top = macro_idx;
    if (macro_idx >= macro_top + list_rows) macro_top = macro_idx - list_rows + 1;
    if (macro_top < 0) macro_top = 0;

    sprintf(hdr, " %s (%d/%d) ", lang_de ? "Makro-Editor" : "Macro Editor", total, MACRO_MAX);
    position(y0, x0);
    out_str(config_ansi(CLR_MENU));
    out_str("\xe2\x94\x8c"); out_str(hdr);
    for (j = utf8_cols(hdr) + 1; j < w - 1; j++) out_str("\xe2\x94\x80");
    out_str("\xe2\x94\x90");

    for (i = 0; i < list_rows; i++) {
        int idx = macro_top + i;
        if (idx < total) {
            MacroDef m;
            config_macro_get(idx, &m);
            sprintf(linebuf, " [%-8s] %-22s %.*s",
                    config_scope_name(m.scope, lang_de), m.name, 26, m.body);
            draw_box_row_text(y0 + 1 + i, x0, w,
                idx == macro_idx ? config_ansi(CLR_MENU_SEL) : config_ansi(CLR_MENU_BOX), linebuf);
        } else {
            draw_box_row_text(y0 + 1 + i, x0, w, config_ansi(CLR_MENU_BOX), "");
        }
    }
    if (total > 0) {
        MacroDef selm;
        config_macro_get(macro_idx, &selm);
        sprintf(linebuf, " > %.*s", w - 6, selm.body);
        draw_box_row_text(y0 + 1 + list_rows, x0, w, config_ansi(CLR_MENU_BOX), linebuf);
        if ((int)strlen(selm.body) > w - 6) {
            sprintf(linebuf, "   %.*s", w - 6, selm.body + (w - 6));
        } else {
            linebuf[0] = 0;
        }
        draw_box_row_text(y0 + 2 + list_rows, x0, w, config_ansi(CLR_MENU_BOX), linebuf);
    } else {
        draw_box_row_text(y0 + 1 + list_rows, x0, w, config_ansi(CLR_MENU_BOX),
            lang_de ? " (Keine Makros - N f\xc3\xbc" "r neu)" : " (No macros - press N to add)");
        draw_box_row_text(y0 + 2 + list_rows, x0, w, config_ansi(CLR_MENU_BOX), "");
    }
    draw_box_row_text(y0 + 3 + list_rows, x0, w, config_ansi(CLR_MENU),
        lang_de ? " Enter:Ausf. E:Bearb. N:Neu D:L\xc3\xb6" "sch. R:Reset S:Speich. ESC "
                : " Enter:Run  E:Edit  N:New  D:Del  R:Reset  S:Save  ESC ");

    position(y0 + 4 + list_rows, x0);
    out_str(config_ansi(CLR_MENU_BOX));
    out_str("\xe2\x94\x94");
    for (j = 0; j < w - 2; j++) out_str("\xe2\x94\x80");
    out_str("\xe2\x94\x98");
    out_str("\033[0m");
}
static size_t visual_col(Line *l, size_t pos)
{
    size_t i, v = 0;
    for (i = 0; i < pos; i++) {
        unsigned char c = (unsigned char)l->data[i];
        if (is_utf8_cont(c)) continue;
        v += c == '\t' ? 8 - v % 8 : 1;
    }
    return v;
}
static size_t col_from_visual(Line *l, size_t target_v)
{
    size_t i = 0, v = 0;
    while (i < l->len) {
        unsigned char c = (unsigned char)l->data[i];
        size_t w = c == '\t' ? 8 - v % 8 : 1;
        if (v + w > target_v) break;
        v += w;
        i++;
        while (i < l->len && is_utf8_cont((unsigned char)l->data[i])) i++;
    }
    return i;
}
static int sel_bounds(size_t *sr, size_t *sc, size_t *er, size_t *ec)
{
    size_t r2 = sel_pinned ? sel_erow : row;
    size_t c2 = sel_pinned ? sel_ecol : col;
    if (sel_active != 1 || (sel_row == r2 && sel_col == c2)) return 0;
    if (sel_row < r2 || (sel_row == r2 && sel_col < c2)) {
        *sr = sel_row; *sc = sel_col; *er = r2; *ec = c2;
    } else {
        *sr = r2; *sc = c2; *er = sel_row; *ec = sel_col;
    }
    return 1;
}
static int line_bounds(size_t *sr, size_t *er)
{
    size_t r2 = sel_pinned ? sel_erow : row;
    size_t v2 = sel_pinned ? sel_evcol : blk_vcol;
    if (sel_active != 2 || sel_vcol != v2) return 0;
    *sr = sel_row < r2 ? sel_row : r2;
    *er = sel_row > r2 ? sel_row : r2;
    return 1;
}
static int block_bounds(size_t *sr, size_t *er, size_t *sv, size_t *ev)
{
    size_t r2 = sel_pinned ? sel_erow : row;
    size_t v2 = sel_pinned ? sel_evcol : blk_vcol;
    if (sel_active != 2 || sel_vcol == v2) return 0;
    *sr = sel_row < r2 ? sel_row : r2;
    *er = sel_row > r2 ? sel_row : r2;
    *sv = sel_vcol < v2 ? sel_vcol : v2;
    *ev = sel_vcol > v2 ? sel_vcol : v2;
    return *sv < *ev;
}
static void sync_vcol(void)
{
    blk_vcol = visual_col(&lines[row], col);
}
static int pad_to_vcol(Line *l, size_t target_v)
{
    size_t cur_v = visual_col(l, l->len);
    if (cur_v < target_v) {
        size_t pad = target_v - cur_v;
        if (!reserve_line(l, l->len + pad)) return 0;
        memset(l->data + l->len, ' ', pad);
        l->len += pad;
    }
    col = col_from_visual(l, target_v);
    return 1;
}
/* Remove the character at the cursor. */
static void delete_character(Line *l)
{
    size_t next = char_next(l->data, l->len, col);
    memmove(l->data + col, l->data + next, l->len - next);
    l->len -= next - col;
    sync_vcol();
}
/* Put a typed character at the cursor. Overwriting replaces one character of any length. */
static int type_character(Line *l, const char *text, size_t n)
{
    size_t next = insert ? col : char_next(l->data, l->len, col);
    if (!reserve_line(l, l->len + n)) return 0;
    memmove(l->data + col + n, l->data + next, l->len - next);
    memcpy(l->data + col, text, n);
    l->len = l->len - (next - col) + n;
    col += n;
    sync_vcol();
    return 1;
}
/* Collect the remaining bytes of a typed character, so that it is one change and one undo step. */
static size_t read_character(int key, char *text)
{
    size_t need = key < 0xc2 || key > 0xf4 ? 1 : key < 0xe0 ? 2 : key < 0xf0 ? 3 : UTF8_MAX, n = 0;
    text[n++] = (char)key;
    while (n < need) {
        int c = term_read_timeout(40);
        if (c < 0) break;
        if (!is_utf8_cont((unsigned char)c)) { unread_key = c; break; }
        text[n++] = (char)c;
    }
    return n;
}
static void begin_selection(int mode)
{
    if (sel_active != mode || sel_pinned) {
        sel_active = mode;
        sel_pinned = 0;
        sel_row = row;
        sel_col = col;
        sel_vcol = blk_vcol;
    }
}
static void put_number(unsigned long value)
{
    char digits[24];
    int n = 0;
    do { digits[n++] = (char)('0' + value % 10); value /= 10; } while (value);
    while (n) out_char(digits[--n]);
}
static void position(int r, int c)
{
    out_str("\033["); put_number((unsigned long)r); out_char(';');
    put_number((unsigned long)c); out_char('H');
}
static void scroll_region(int top_row, int bot_row)
{
    out_str("\033["); put_number((unsigned long)top_row); out_char(';');
    put_number((unsigned long)bot_row); out_char('r');
}
static int gutter_width(void)
{
    return show_numbers ? 5 : 1;
}
static int right_border_col(void)
{
    int g = gutter_width();
    int rc = cols;
    if (wrap_width > 0) {
        if ((int)left < wrap_width) {
            int want = g + (wrap_width - (int)left) + 1;
            if (want < rc) rc = want;
        } else {
            rc = g + 2;
        }
    }
    if (rc < g + 2) rc = cols;
    return rc;
}
static int editor_text_cols(void)
{
    int tc = right_border_col() - gutter_width() - 1;
    return tc > 0 ? tc : 1;
}
static size_t clamp_wrap_vcol(size_t v)
{
    if (wrap_width > 0 && v >= (size_t)wrap_width) return (size_t)(wrap_width - 1);
    return v;
}
static void draw_gutter(size_t index)
{
    if (index < count) {
        out_str(index == row ? config_ansi(CLR_GUTTER_CUR) : config_ansi(CLR_GUTTER));
        if (show_numbers) {
            unsigned long num = (unsigned long)(index + 1);
            char digits[12];
            int n = 0, pad;
            do { digits[n++] = (char)('0' + num % 10); num /= 10; } while (num);
            for (pad = 4 - n; pad > 0; pad--) out_char(' ');
            if (n > 4) n = 4;
            while (n) out_char(digits[--n]);
        }
        if (index == row) out_str("\xc2\xbb");
        else if (left > 0 && lines[index].len > 0) out_str("\xc2\xab");
        else out_str("\xe2\x94\x82");
    } else {
        out_str("\033[2m");
        out_str(config_ansi(CLR_GUTTER));
        if (show_numbers) out_str("    ");
        out_str("\xe2\x94\x82");
    }
    out_str("\033[0m");
}
static void draw_right_border(size_t index, int screenrow)
{
    int rc = right_border_col();
    int text_rows = rows > 2 ? rows - 2 : 1;
    int rel = screenrow - 2;
    int thumb_h = text_rows, thumb_y = 0;
    if (count > (size_t)text_rows) {
        size_t max_top = count - (size_t)text_rows;
        thumb_h = (int)(((unsigned long)text_rows * (unsigned long)text_rows) / (unsigned long)count);
        if (thumb_h < 1) thumb_h = 1;
        if (thumb_h > text_rows) thumb_h = text_rows;
        thumb_y = (int)(((unsigned long)top * (unsigned long)(text_rows - thumb_h)) / (unsigned long)max_top);
        if (thumb_y > text_rows - thumb_h) thumb_y = text_rows - thumb_h;
    }
    position(screenrow, rc);
    if (rel >= thumb_y && rel < thumb_y + thumb_h) {
        out_str(config_ansi(CLR_GUTTER));
        out_str("\033[7m\xe2\x94\x82\033[0m");
    } else if (index < count) {
        out_str(config_ansi(CLR_GUTTER));
        out_str("\xe2\x94\x82\033[0m");
    } else {
        out_str("\033[2m");
        out_str(config_ansi(CLR_GUTTER));
        out_str("\xe2\x94\x82\033[0m");
    }
    out_str("\033[K");
}
static int comment_state_at(size_t target)
{
    int in_com = 0;
    size_t i;
    if (syntax_mode != SYN_C) return 0;
    for (i = 0; i < target && i < count; i++) {
        in_com = syntax_scan_comment(SYN_C, lines[i].data, lines[i].len, in_com);
    }
    return in_com;
}
static void apply_style(int *cur_style, int want_style)
{
    if (want_style == *cur_style) return;
    if (*cur_style) out_str("\033[0m");
    if (want_style == 1) out_str(config_ansi(CLR_SELECTION));
    else if (want_style == 2) out_str(config_ansi(CLR_MATCH));
    else if (want_style >= 10) out_str(theme_syn(want_style - 10));
    *cur_style = want_style;
}
static void draw_line(size_t index, int screenrow)
{
    size_t i, v = 0, sr = 0, sc = 0, er = 0, ec = 0, sv = 0, ev = 0;
    int printed = 0, has_sel = 0, has_blk = 0, has_whole = 0, cur_style = 0;
    size_t sel_s = 0, sel_e = 0, match_end = 0;
    int text_cols = editor_text_cols();
    if (text_cols < 1) text_cols = 1;
    position(screenrow, 1);
    draw_gutter(index);
    if (index < count) {
        Line *l = &lines[index];
        if (syntax_mode != SYN_OFF && l->len > 0) {
            int in_com = comment_state_at(index);
            syntax_highlight_line(syntax_mode, l->data, l->len, line_toks, sizeof(line_toks), in_com);
        }
        if (sel_bounds(&sr, &sc, &er, &ec) && index >= sr && index <= er) {
            has_sel = 1;
            sel_s = index == sr ? sc : 0;
            sel_e = index == er ? ec : l->len;
        } else if (line_bounds(&sr, &er) && index >= sr && index <= er) {
            has_whole = 1;
        } else if (block_bounds(&sr, &er, &sv, &ev) && index >= sr && index <= er) {
            has_blk = 1;
        }
        for (i = 0; i < l->len && printed < text_cols; ) {
            unsigned char c = (unsigned char)l->data[i];
            size_t seq_end = i + 1;
            int want_stream = has_whole || (has_sel && i >= sel_s && i < sel_e);
            int in_match = 0;
            int syn_tok = (syntax_mode != SYN_OFF && i < sizeof(line_toks)) ? (int)line_toks[i] : TOK_TEXT;
            int base_style = syn_tok ? (10 + syn_tok) : 0;
            if (find_hl && find_len > 0) {
                if (i >= match_end && i + find_len <= l->len &&
                    memcmp(l->data + i, find_buf, find_len) == 0) {
                    match_end = i + find_len;
                }
                if (i < match_end) in_match = 1;
            }
            if (c >= 0x80) {
                while (seq_end < l->len && is_utf8_cont((unsigned char)l->data[seq_end])) seq_end++;
            }
            if (c == '\t') {
                size_t width = 8 - v % 8;
                size_t j;
                for (j = 0; j < width && printed < text_cols; j++, v++) {
                    if (v >= left) {
                        int want_sel = has_blk ? (v >= sv && v < ev ? 1 : 0) : want_stream;
                        int want_style = want_sel ? 1 : (in_match ? 2 : base_style);
                        apply_style(&cur_style, want_style);
                        out_char(' ');
                        printed++;
                    }
                }
            } else {
                if (v >= left) {
                    int want_sel = has_blk ? (v >= sv && v < ev ? 1 : 0) : want_stream;
                    int want_style = want_sel ? 1 : (in_match ? 2 : base_style);
                    apply_style(&cur_style, want_style);
                    if (c < 32 || c == 127) {
                        out_char('?');
                    } else {
                        size_t k;
                        for (k = i; k < seq_end; k++) out_char(l->data[k]);
                    }
                    printed++;
                }
                v++;
            }
            i = seq_end;
        }
        if (has_whole) {
            apply_style(&cur_style, 1);
            while (printed < text_cols) { out_char(' '); printed++; }
        } else if (has_blk && ev > v) {
            while (v < ev && printed < text_cols) {
                if (v >= left) {
                    apply_style(&cur_style, (v >= sv && v < ev) ? 1 : 0);
                    out_char(' ');
                    printed++;
                }
                v++;
            }
        } else if (has_sel && index < er && printed < text_cols && v >= left) {
            apply_style(&cur_style, 1);
            out_char(' ');
            printed++;
        }
        if (cur_style) out_str("\033[0m");
    }
    out_str("\033[K");
    draw_right_border(index, screenrow);
}
static void draw(int full, int line_dirty)
{
    int i, nr, nc, hscrolled = 0, gutter, text_cols;
    size_t old_top = drawn_top;
    size_t old_left = left;
    size_t v = blk_vcol;
    term_size(&nr, &nc);
    if (nr < 3) nr = 3;
    if (nc < 10) nc = 10;
    if (nr != rows || nc != cols) { rows = nr; cols = nc; out_str("\033[2J"); full = 1; }
    gutter = gutter_width();
    text_cols = editor_text_cols();
    if (text_cols < 1) text_cols = 1;
    if (row < top) top = row;
    if (row >= top + (size_t)(rows - 2)) top = row - (size_t)(rows - 3);
    {
        size_t max_tc = (size_t)(cols - gutter - 1 > 0 ? cols - gutter - 1 : 1);
        size_t hstep = max_tc / 4;
        if (hstep < 8) hstep = 8;
        if (hstep > max_tc) hstep = max_tc;
        if (v < left) {
            left = v > hstep ? v - hstep : 0;
            hscrolled = 1;
        } else if (v >= left + (size_t)text_cols) {
            left = v - max_tc + hstep;
            hscrolled = 1;
        }
        if (wrap_width > 0) {
            size_t max_left = (size_t)wrap_width > max_tc ? (size_t)wrap_width - max_tc : 0;
            if (left > max_left) { left = max_left; hscrolled = 1; }
        }
        text_cols = editor_text_cols();
    }
    if (hscrolled && top != old_top) full = 1;
    out_str("\033[?25l");
    if (!full && !hscrolled && top != old_top) {
        int text_rows = rows - 2;
        if (top > old_top && top - old_top <= 4 && (size_t)text_rows > top - old_top) {
            int step = (int)(top - old_top);
            scroll_region(2, rows - 1);
            position(rows - 1, 1);
            for (i = 0; i < step; i++) out_str("\033D");
            out_str("\033[r");
            for (i = 0; i < step; i++) draw_line(top + (size_t)(text_rows - step + i), rows - step + i);
            for (i = 0; i < text_rows; i++) draw_right_border(top + (size_t)i, i + 2);
        } else if (old_top > top && old_top - top <= 4 && (size_t)text_rows > old_top - top) {
            int step = (int)(old_top - top);
            scroll_region(2, rows - 1);
            position(2, 1);
            for (i = 0; i < step; i++) out_str("\033M");
            out_str("\033[r");
            for (i = 0; i < step; i++) draw_line(top + (size_t)i, 2 + i);
            for (i = 0; i < text_rows; i++) draw_right_border(top + (size_t)i, i + 2);
        } else {
            full = 1;
        }
    }
    if (full) {
        draw_menu_bar();
        for (i = 0; i < rows - 2; i++) draw_line(top + (size_t)i, i + 2);
    } else if (hscrolled) {
        size_t min_left = old_left < left ? old_left : left;
        int mark_changed = (old_left == 0) != (left == 0);
        for (i = 0; i < rows - 2; i++) {
            size_t idx = top + (size_t)i;
            if (idx < count && visual_col(&lines[idx], lines[idx].len) > min_left) {
                draw_line(idx, i + 2);
            } else if ((mark_changed && idx < count && lines[idx].len > 0) || idx == row || idx == prev_row) {
                position(i + 2, 1);
                draw_gutter(idx);
            }
        }
    } else {
        if (prev_row != row && prev_row >= top && prev_row < top + (size_t)(rows - 2)) {
            position((int)(prev_row - top) + 2, 1);
            draw_gutter(prev_row);
        }
        if (line_dirty) {
            draw_line(row, (int)(row - top) + 2);
        } else if (prev_row != row) {
            position((int)(row - top) + 2, 1);
            draw_gutter(row);
        }
    }
    prev_row = row;
    drawn_top = top;
    position(rows, 1);
    out_str(config_ansi(CLR_STATUS));
    {
        int bar_w = right_border_col();
        if (wrap_mode) {
            char wp[48];
            int used;
            sprintf(wp, " %s [%s] (0=%s): ",
                    lang_de ? "Umbruch" : "Wrap",
                    syntax_mode == SYN_OFF ? (lang_de ? "Aus" : "Off") : syntax_name(syntax_mode),
                    lang_de ? "Aus" : "Off");
            used = utf8_cols(wp);
            out_str(wp);
            for (i = 0; (size_t)i < wrap_len && used < bar_w - 1; i++) {
                out_char(wrap_buf[i]);
                used++;
            }
            while (used < bar_w) { out_char(' '); used++; }
            out_str("\033[0m\033[K");
            position(rows, utf8_cols(wp) + (int)wrap_len + 1);
            out_str("\033[?25h");
            out_flush();
            fflush(stdout);
            return;
        }
        if (find_mode) {
            const char *prompt = lang_de ? " Suchen: " : " Find: ";
            int used = utf8_cols(prompt), cur_x;
            out_str(prompt);
            for (i = 0; (size_t)i < find_len && used < bar_w - 1; i++) {
                out_char(find_buf[i]);
                if (!is_utf8_cont((unsigned char)find_buf[i])) used++;
            }
            cur_x = used + 1;
            while (used < bar_w) { out_char(' '); used++; }
            out_str("\033[0m\033[K");
            position(rows, cur_x);
            out_str("\033[?25h");
            out_flush();
            fflush(stdout);
            return;
        }
        {
            int used = 0;
            for (i = 0; i < 30 && filename[i] && used < bar_w - 1; i++, used++) out_char(filename[i]);
            if (bar_w >= 40) {
                unsigned long r1 = (unsigned long)(row + 1), c1 = (unsigned long)(blk_vcol + 1), t;
                if (modified) { out_str(" *"); used += 2; }
                out_str("  "); used += 2;
                put_number(r1); t = r1; do { used++; t /= 10; } while (t);
                out_char(':'); used++;
                put_number(c1); t = c1; do { used++; t /= 10; } while (t);
                out_str("  "); used += 2;
                if (insert) out_str("INS  "); else out_str("OVR  ");
                used += 5;
                if (syntax_mode != SYN_OFF && used + 12 < bar_w) {
                    const char *sn = syntax_name(syntax_mode);
                    out_char('['); out_str(sn); out_str("] ");
                    used += utf8_cols(sn) + 3;
                }
                if (wrap_width > 0 && used + 7 < bar_w) {
                    char wb[16];
                    sprintf(wb, "W:%d ", wrap_width);
                    out_str(wb);
                    used += (int)strlen(wb);
                }
                if (sel_active == 1 && used + 5 <= bar_w) { out_str(sel_sticky ? "SEL* " : "SEL  "); used += 5; }
                else if (sel_active == 2 && sel_vcol == (sel_pinned ? sel_evcol : blk_vcol) && used + 5 <= bar_w) { out_str(sel_sticky ? "LIN* " : "LINE "); used += 5; }
                else if (sel_active == 2 && used + 5 <= bar_w) { out_str(sel_sticky ? "BLK* " : "BLK  "); used += 5; }
                for (i = 0; message[i] && used < bar_w; i++, used++) out_char(message[i]);
            }
            while (used < bar_w) { out_char(' '); used++; }
        }
    }
    out_str("\033[0m\033[K");
    if (macro_open) {
        draw_menu_bar();
        draw_macro_editor();
    } else if (color_open) {
        draw_menu_bar();
        draw_color_editor();
    } else if (menu_open) {
        draw_menu_bar();
        draw_menu_dropdown();
    } else {
        position((int)(row - top) + 2, (int)(v - left) + 1 + gutter);
        out_str("\033[?25h");
    }
    out_flush();
    fflush(stdout);
}
static int split_line(void)
{
    Line tail;
    Line *l = &lines[row];
    memset((char *)&tail, 0, sizeof(tail));
    tail.eol = l->eol; tail.len = l->len - col;
    if (tail.len && !reserve_line(&tail, tail.len)) return 0;
    if (tail.len) memcpy(tail.data, l->data + col, tail.len);
    if (!add_line(row + 1)) { free(tail.data); return 0; }
    l = &lines[row]; l->len = col; l->eol = default_eol;
    lines[row + 1].data = tail.data;
    lines[row + 1].len = tail.len;
    lines[row + 1].cap = tail.cap;
    lines[row + 1].eol = tail.eol;
    row++; col = 0; return 1;
}
static int auto_wrap_line(void)
{
    Line *l;
    size_t lead = 0, cut = 0, v = 0, brk = 0, head_len, tail_start, tail_len, orig_col;
    char *ndata;
    if (wrap_width <= 0) return 0;
    l = &lines[row];
    if (visual_col(l, l->len) <= (size_t)wrap_width) return 0;
    while (lead < l->len && lead < 32 && (l->data[lead] == ' ' || l->data[lead] == '\t')) lead++;
    if (visual_col(l, lead) + 2 >= (size_t)wrap_width) lead = 0;
    while (cut < l->len) {
        unsigned char c = (unsigned char)l->data[cut];
        size_t nv = v;
        if (!is_utf8_cont(c)) nv += (c == '\t') ? (8 - v % 8) : 1;
        if (nv > (size_t)wrap_width) break;
        v = nv;
        cut++;
    }
    while (cut < l->len && is_utf8_cont((unsigned char)l->data[cut])) cut++;
    if (cut == 0) {
        cut = 1;
        while (cut < l->len && is_utf8_cont((unsigned char)l->data[cut])) cut++;
    }
    if (cut >= l->len) return 0;
    {
        size_t s = cut;
        while (s > lead) {
            if (l->data[s] == ' ' || l->data[s] == '\t') { brk = s; break; }
            s--;
        }
        if (!brk && l->data[cut] == ' ') brk = cut;
    }
    if (brk > lead) {
        head_len = brk;
        tail_start = brk + 1;
    } else {
        head_len = cut;
        tail_start = cut;
    }
    tail_len = l->len - tail_start;
    orig_col = col;
    ndata = (char *)malloc(lead + tail_len + 1);
    if (!ndata) return 0;
    if (lead) memcpy(ndata, l->data, lead);
    if (tail_len) memcpy(ndata + lead, l->data + tail_start, tail_len);
    if (!add_line(row + 1)) { free(ndata); return 0; }
    l = &lines[row];
    lines[row + 1].data = ndata;
    lines[row + 1].len = lead + tail_len;
    lines[row + 1].cap = lead + tail_len + 1;
    lines[row + 1].eol = l->eol;
    l->eol = default_eol;
    l->len = head_len;
    if (orig_col >= tail_start) {
        row++;
        col = lead + (orig_col - tail_start);
    } else if (orig_col > head_len) {
        row++;
        col = lead;
    }
    sync_vcol();
    return 1;
}
static int join_next(size_t at)
{
    Line *a = &lines[at], *b = &lines[at + 1];
    if (!reserve_line(a, a->len + b->len)) return 0;
    if (b->len) memcpy(a->data + a->len, b->data, b->len);
    a->len += b->len; a->eol = b->eol; free(b->data);
    memmove((char *)b, (char *)(b + 1), (count - at - 2) * sizeof(Line)); count--;
    return 1;
}
static void free_line_array(Line *arr, size_t n)
{
    size_t i;
    if (!arr) return;
    for (i = 0; i < n; i++) free(arr[i].data);
    free((char *)arr);
}
static Line *clone_lines(size_t sr, size_t n)
{
    Line *arr;
    size_t i;
    if (!n) return (Line *)0;
    arr = (Line *)malloc(n * sizeof(Line));
    if (!arr) return (Line *)0;
    memset((char *)arr, 0, n * sizeof(Line));
    for (i = 0; i < n; i++) {
        Line *src = &lines[sr + i];
        arr[i].len = src->len;
        arr[i].cap = src->len;
        arr[i].eol = src->eol;
        if (src->len) {
            arr[i].data = (char *)malloc(src->len);
            if (!arr[i].data) { free_line_array(arr, i); return (Line *)0; }
            memcpy(arr[i].data, src->data, src->len);
        }
    }
    return arr;
}
static int apply_lines(size_t sr, size_t cur_cnt, Line *src, size_t src_cnt)
{
    size_t i, new_total = count - cur_cnt + src_cnt;
    Line *copies = (Line *)0;
    if (src_cnt) {
        copies = (Line *)malloc(src_cnt * sizeof(Line));
        if (!copies) return 0;
        memset((char *)copies, 0, src_cnt * sizeof(Line));
        for (i = 0; i < src_cnt; i++) {
            copies[i].len = src[i].len;
            copies[i].cap = src[i].len;
            copies[i].eol = src[i].eol;
            if (src[i].len) {
                copies[i].data = (char *)malloc(src[i].len);
                if (!copies[i].data) { free_line_array(copies, i); return 0; }
                memcpy(copies[i].data, src[i].data, src[i].len);
            }
        }
    }
    if (new_total > capacity) {
        size_t n = capacity != 0 ? capacity * 2 : 32;
        Line *p;
        while (n < new_total) n *= 2;
        p = (Line *)realloc((char *)lines, n * sizeof(Line));
        if (!p) { free_line_array(copies, src_cnt); return 0; }
        lines = p; capacity = n;
    }
    for (i = 0; i < cur_cnt; i++) free(lines[sr + i].data);
    if (count > sr + cur_cnt) {
        memmove((char *)(lines + sr + src_cnt), (char *)(lines + sr + cur_cnt),
                (count - sr - cur_cnt) * sizeof(Line));
    }
    for (i = 0; i < src_cnt; i++) {
        lines[sr + i].data = copies[i].data;
        lines[sr + i].len = copies[i].len;
        lines[sr + i].cap = copies[i].cap;
        lines[sr + i].eol = copies[i].eol;
    }
    free((char *)copies);
    count = new_total;
    return 1;
}
static void undo_free_step(UndoStep *s)
{
    free_line_array(s->old_lines, s->old_cnt);
    free_line_array(s->new_lines, s->new_cnt);
    s->old_lines = (Line *)0;
    s->new_lines = (Line *)0;
    s->old_cnt = 0;
    s->new_cnt = 0;
}
static void undo_begin(size_t sr, size_t old_cnt)
{
    if (undo_rec_active) {
        free_line_array(undo_rec_old_lines, undo_rec_old_cnt);
        undo_rec_old_lines = (Line *)0;
        undo_rec_active = 0;
    }
    if (sr >= count) return;
    if (sr + old_cnt > count) old_cnt = count - sr;
    undo_rec_old_lines = clone_lines(sr, old_cnt);
    if (!undo_rec_old_lines && old_cnt) return;
    undo_rec_sr = sr;
    undo_rec_old_cnt = old_cnt;
    undo_rec_b_row = row;
    undo_rec_b_col = col;
    undo_rec_active = 1;
}
static void undo_cancel(void)
{
    if (!undo_rec_active) return;
    free_line_array(undo_rec_old_lines, undo_rec_old_cnt);
    undo_rec_old_lines = (Line *)0;
    undo_rec_active = 0;
}
static void undo_end(size_t new_cnt)
{
    Line *new_lines;
    int i;
    UndoStep *slot;
    if (!undo_rec_active) return;
    undo_rec_active = 0;
    if (undo_rec_sr + new_cnt > count) new_cnt = count > undo_rec_sr ? count - undo_rec_sr : 0;
    new_lines = clone_lines(undo_rec_sr, new_cnt);
    if (!new_lines && new_cnt) {
        free_line_array(undo_rec_old_lines, undo_rec_old_cnt);
        undo_rec_old_lines = (Line *)0;
        return;
    }
    for (i = undo_pos; i < undo_top; i++) undo_free_step(&undo_buf[i]);
    undo_top = undo_pos;
    if (undo_pos >= UNDO_MAX) {
        undo_free_step(&undo_buf[0]);
        memmove((char *)&undo_buf[0], (char *)&undo_buf[1], (UNDO_MAX - 1) * sizeof(UndoStep));
        undo_pos = UNDO_MAX - 1;
        undo_top = UNDO_MAX - 1;
    }
    slot = &undo_buf[undo_pos];
    slot->sr = undo_rec_sr;
    slot->old_cnt = undo_rec_old_cnt;
    slot->new_cnt = new_cnt;
    slot->b_row = undo_rec_b_row;
    slot->b_col = undo_rec_b_col;
    slot->a_row = row;
    slot->a_col = col;
    slot->old_lines = undo_rec_old_lines;
    slot->new_lines = new_lines;
    undo_rec_old_lines = (Line *)0;
    undo_pos++;
    undo_top = undo_pos;
}
static int do_undo(void)
{
    UndoStep *s;
    if (undo_pos <= 0) { message = lang_de ? "Nichts zum R\xc3\xbc" "ckg\xc3\xa4" "ngig" : "Nothing to undo"; return 0; }
    s = &undo_buf[undo_pos - 1];
    if (!apply_lines(s->sr, s->new_cnt, s->old_lines, s->old_cnt)) { message = "Out of memory"; return 0; }
    undo_pos--;
    row = s->b_row < count ? s->b_row : count - 1;
    col = s->b_col <= lines[row].len ? s->b_col : lines[row].len;
    sync_vcol();
    sel_active = 0; sel_sticky = 0; sel_pinned = 0;
    modified = 1;
    message = lang_de ? "R\xc3\xbc" "ckg\xc3\xa4" "ngig" : "Undo";
    return 1;
}
static int do_redo(void)
{
    UndoStep *s;
    if (undo_pos >= undo_top) { message = lang_de ? "Nichts zum Wiederholen" : "Nothing to redo"; return 0; }
    s = &undo_buf[undo_pos];
    if (!apply_lines(s->sr, s->old_cnt, s->new_lines, s->new_cnt)) { message = "Out of memory"; return 0; }
    undo_pos++;
    row = s->a_row < count ? s->a_row : count - 1;
    col = s->a_col <= lines[row].len ? s->a_col : lines[row].len;
    sync_vcol();
    sel_active = 0; sel_sticky = 0; sel_pinned = 0;
    modified = 1;
    message = lang_de ? "Wiederholt" : "Redo";
    return 1;
}
static int do_find(int from_next)
{
    size_t pass, r, start_r = row, start_c = col;
    size_t hit_r = 0, hit_c = 0, total = 0, cur_num = 0;
    int found = 0, wrapped = 0;
    if (!find_len) { find_hl = 0; message = lang_de ? "Kein Suchbegriff" : "Empty search"; return 0; }
    if (from_next) {
        if (start_c < lines[start_r].len) start_c++;
        else if (start_r + 1 < count) { start_r++; start_c = 0; }
        else { start_r = 0; start_c = 0; }
    }
    for (pass = 0; pass < 2 && !found; pass++) {
        size_t r_from = pass == 0 ? start_r : 0;
        size_t r_to = pass == 0 ? count : start_r + 1;
        for (r = r_from; r < r_to && !found; r++) {
            Line *l = &lines[r];
            size_t c_from = (pass == 0 && r == start_r) ? start_c : 0;
            size_t c_end = (pass == 1 && r == start_r) ? start_c : l->len;
            size_t pos;
            if (l->len < find_len) continue;
            for (pos = c_from; pos + find_len <= l->len && pos <= c_end; pos++) {
                if (memcmp(l->data + pos, find_buf, find_len) == 0) {
                    hit_r = r; hit_c = pos; found = 1; wrapped = (pass == 1);
                    break;
                }
            }
        }
    }
    if (!found) {
        find_hl = 0;
        message = lang_de ? "Nicht gefunden" : "Not found";
        return 0;
    }
    for (r = 0; r < count; r++) {
        Line *l = &lines[r];
        size_t pos = 0;
        while (pos + find_len <= l->len) {
            if (memcmp(l->data + pos, find_buf, find_len) == 0) {
                total++;
                if (r == hit_r && pos == hit_c) cur_num = total;
                pos += find_len;
            } else {
                pos++;
            }
        }
    }
    row = hit_r; col = hit_c; sync_vcol();
    sel_active = 1; sel_sticky = 0; sel_pinned = 1;
    sel_row = hit_r; sel_col = hit_c;
    sel_erow = hit_r; sel_ecol = hit_c + find_len;
    find_hl = 1;
    sprintf(find_msg, "%s %lu/%lu%s",
            lang_de ? "Treffer" : "Match",
            (unsigned long)cur_num, (unsigned long)total,
            wrapped ? (lang_de ? " (vorn)" : " (wrap)") : "");
    message = find_msg;
    return 1;
}
static int copy_selection(void)
{
    size_t sr, sc, er, ec, sv, ev, r, total = 0, pos = 0;
    char *buf;
    if (line_bounds(&sr, &er)) {
        for (r = sr; r <= er; r++) total += lines[r].len + 1;
        if (total + 1 > clip_cap) {
            size_t ncap = total + 1;
            buf = (char *)realloc(clip_data, ncap);
            if (!buf) { message = "Out of memory"; return 0; }
            clip_data = buf; clip_cap = ncap;
        }
        for (r = sr; r <= er; r++) {
            if (lines[r].len) {
                memcpy(clip_data + pos, lines[r].data, lines[r].len);
                pos += lines[r].len;
            }
            clip_data[pos++] = '\n';
        }
        clip_data[pos] = 0;
        clip_len = pos;
        clip_block = 0;
        message = "Copied lines";
        return 1;
    }
    if (block_bounds(&sr, &er, &sv, &ev)) {
        for (r = sr; r <= er; r++) {
            size_t a = col_from_visual(&lines[r], sv);
            size_t b = col_from_visual(&lines[r], ev);
            total += (b > a ? b - a : 0) + (r < er ? 1 : 0);
        }
        if (total + 1 > clip_cap) {
            size_t ncap = total + 1;
            buf = (char *)realloc(clip_data, ncap);
            if (!buf) { message = "Out of memory"; return 0; }
            clip_data = buf; clip_cap = ncap;
        }
        for (r = sr; r <= er; r++) {
            size_t a = col_from_visual(&lines[r], sv);
            size_t b = col_from_visual(&lines[r], ev);
            if (b > a) { memcpy(clip_data + pos, lines[r].data + a, b - a); pos += b - a; }
            if (r < er) clip_data[pos++] = '\n';
        }
        clip_data[pos] = 0;
        clip_len = pos;
        clip_block = 1;
        message = "Copied block";
        return 1;
    }
    if (!sel_bounds(&sr, &sc, &er, &ec)) { message = "No selection"; return 0; }
    for (r = sr; r <= er; r++) {
        size_t a = r == sr ? sc : 0;
        size_t b = r == er ? ec : lines[r].len;
        total += (b - a) + (r < er ? 1 : 0);
    }
    if (total + 1 > clip_cap) {
        size_t ncap = total + 1;
        buf = (char *)realloc(clip_data, ncap);
        if (!buf) { message = "Out of memory"; return 0; }
        clip_data = buf; clip_cap = ncap;
    }
    for (r = sr; r <= er; r++) {
        size_t a = r == sr ? sc : 0;
        size_t b = r == er ? ec : lines[r].len;
        if (b > a) { memcpy(clip_data + pos, lines[r].data + a, b - a); pos += b - a; }
        if (r < er) clip_data[pos++] = '\n';
    }
    clip_data[pos] = 0;
    clip_len = pos;
    clip_block = 0;
    message = "Copied";
    return 1;
}
static int delete_selection(void)
{
    size_t sr, sc, er, ec, sv, ev, k;
    if (line_bounds(&sr, &er)) {
        size_t n = er - sr + 1;
        if (n >= count) {
            for (k = 1; k < count; k++) free(lines[k].data);
            lines[0].len = 0;
            count = 1;
            row = 0; col = 0;
        } else {
            for (k = sr; k <= er; k++) free(lines[k].data);
            memmove((char *)(lines + sr), (char *)(lines + er + 1),
                    (count - er - 1) * sizeof(Line));
            count -= n;
            row = sr < count ? sr : count - 1;
            col = 0;
        }
        sel_active = 0; sel_sticky = 0; sel_pinned = 0; modified = 1;
        sync_vcol();
        return 1;
    }
    if (block_bounds(&sr, &er, &sv, &ev)) {
        for (k = sr; k <= er; k++) {
            Line *l = &lines[k];
            size_t a = col_from_visual(l, sv);
            size_t b = col_from_visual(l, ev);
            if (b > a) {
                memmove(l->data + a, l->data + b, l->len - b);
                l->len -= (b - a);
            }
        }
        row = sr; col = col_from_visual(&lines[row], sv);
        blk_vcol = sv;
        sel_active = 0; sel_sticky = 0; sel_pinned = 0; modified = 1;
        return 1;
    }
    if (!sel_bounds(&sr, &sc, &er, &ec)) { sel_active = 0; sel_sticky = 0; sel_pinned = 0; return 0; }
    if (sr == er) {
        Line *l = &lines[sr];
        memmove(l->data + sc, l->data + ec, l->len - ec);
        l->len -= (ec - sc);
    } else {
        Line *first = &lines[sr];
        Line *last = &lines[er];
        size_t tail_len = last->len - ec;
        if (!reserve_line(first, sc + tail_len)) { message = "Out of memory"; return 0; }
        if (tail_len) memcpy(first->data + sc, last->data + ec, tail_len);
        first->len = sc + tail_len;
        first->eol = last->eol;
        for (k = sr + 1; k <= er; k++) free(lines[k].data);
        memmove((char *)(lines + sr + 1), (char *)(lines + er + 1),
                (count - er - 1) * sizeof(Line));
        count -= (er - sr);
    }
    row = sr; col = sc; sync_vcol(); sel_active = 0; sel_sticky = 0; sel_pinned = 0; modified = 1;
    return 1;
}
static int paste_segment(Line *l, size_t at, const char *src, size_t len)
{
    if (!len) return 1;
    if (insert) {
        if (!reserve_line(l, l->len + len)) return 0;
        memmove(l->data + at + len, l->data + at, l->len - at);
        memcpy(l->data + at, src, len);
        l->len += len;
    } else {
        /* Replace as many characters as the text has. */
        size_t end = at, i;
        for (i = 0; i < len; i = char_next(src, len, i)) end = char_next(l->data, l->len, end);
        if (!reserve_line(l, l->len + len)) return 0;
        memmove(l->data + at + len, l->data + end, l->len - end);
        memcpy(l->data + at, src, len);
        l->len = l->len - (end - at) + len;
    }
    return 1;
}
static int paste_clipboard(void)
{
    size_t i = 0;
    if (!clip_len) { message = "Clipboard empty"; return 0; }
    if (sel_active && !sel_pinned) delete_selection();
    if (clip_block) {
        size_t base_row = row;
        size_t target_v = blk_vcol;
        size_t line_idx = 0;
        while (i <= clip_len) {
            size_t seg = i;
            size_t r = base_row + line_idx;
            Line *l;
            size_t at, cur_v;
            while (seg < clip_len && clip_data[seg] != '\n') seg++;
            if (r >= count) {
                if (!add_line(count)) { message = "Out of memory"; return 0; }
                lines[count - 1].eol = default_eol;
            }
            l = &lines[r];
            cur_v = visual_col(l, l->len);
            if (cur_v < target_v) {
                size_t pad = target_v - cur_v;
                if (!reserve_line(l, l->len + pad)) { message = "Out of memory"; return 0; }
                memset(l->data + l->len, ' ', pad);
                l->len += pad;
            }
            at = col_from_visual(l, target_v);
            if (!paste_segment(l, at, clip_data + i, seg - i)) { message = "Out of memory"; return 0; }
            row = r; col = at + (seg - i);
            if (seg >= clip_len) break;
            i = seg + 1;
            line_idx++;
        }
        sync_vcol();
    } else {
        if (!pad_to_vcol(&lines[row], blk_vcol)) { message = "Out of memory"; return 0; }
        while (i < clip_len) {
            size_t seg = i;
            while (seg < clip_len && clip_data[seg] != '\n') seg++;
            if (seg > i) {
                if (!paste_segment(&lines[row], col, clip_data + i, seg - i)) {
                    message = "Out of memory"; return 0;
                }
                col += (seg - i);
            }
            if (seg < clip_len && clip_data[seg] == '\n') {
                if (insert) {
                    if (!split_line()) { message = "Out of memory"; return 0; }
                } else {
                    if (row + 1 < count) { row++; col = 0; }
                    else {
                        if (!add_line(count)) { message = "Out of memory"; return 0; }
                        lines[row].eol = default_eol;
                        row++; col = 0;
                    }
                }
                i = seg + 1;
            } else {
                i = seg;
            }
        }
        sync_vcol();
    }
    modified = 1; message = clip_block ? "Pasted block" : "Pasted";
    return 1;
}
static int macro_insert_text(const char *s, size_t n)
{
    Line *l;
    size_t i;
    if (!n) return 1;
    l = &lines[row];
    if (!pad_to_vcol(l, blk_vcol)) return 0;
    for (i = 0; i < n; i++) {
        if (s[i] == '\n') {
            if (!split_line()) return 0;
            blk_vcol = 0;
            l = &lines[row];
        } else {
            if (!reserve_line(l, l->len + 1)) return 0;
            memmove(l->data + col + 1, l->data + col, l->len - col);
            l->data[col++] = s[i];
            l->len++;
            sync_vcol();
        }
    }
    return 1;
}
static const char *macro_comment_prefix(void)
{
    if (syntax_mode == SYN_ASM) return "; ";
    if (syntax_mode == SYN_MD) return "> ";
    return "// ";
}
static void macro_comment_lines(int uncomment)
{
    size_t sr, er, r;
    const char *pfx = macro_comment_prefix();
    size_t plen = strlen(pfx);
    if (sel_active) {
        if (sel_active == 2) {
            size_t sv, ev;
            block_bounds(&sr, &er, &sv, &ev);
        } else {
            size_t sc, ec;
            sel_bounds(&sr, &sc, &er, &ec);
        }
    } else {
        sr = row; er = row;
    }
    for (r = sr; r <= er && r < count; r++) {
        Line *l = &lines[r];
        if (!uncomment) {
            if (reserve_line(l, l->len + plen)) {
                memmove(l->data + plen, l->data, l->len);
                memcpy(l->data, pfx, plen);
                l->len += plen;
                if (r == row) col += plen;
            }
        } else {
            size_t lead = 0, rem = 0;
            while (lead < l->len && (l->data[lead] == ' ' || l->data[lead] == '\t')) lead++;
            if (lead + plen <= l->len && memcmp(l->data + lead, pfx, plen) == 0) {
                rem = plen;
            } else if (plen > 1 && lead + plen - 1 <= l->len && memcmp(l->data + lead, pfx, plen - 1) == 0) {
                rem = plen - 1;
            }
            if (rem) {
                memmove(l->data + lead, l->data + lead + rem, l->len - lead - rem);
                l->len -= rem;
                if (r == row) {
                    if (col > lead + rem) col -= rem;
                    else if (col > lead) col = lead;
                }
            }
        }
    }
    sync_vcol();
}
static void macro_expand_var(const char *var, char *out, size_t cap)
{
    const char *base = filename ? filename : "";
    const char *p = base;
    out[0] = 0;
    while (*p) {
        if (*p == '/' || *p == '\\') base = p + 1;
        p++;
    }
    if (strcmp(var, "FILE") == 0) {
        sprintf(out, "%.*s", (int)(cap - 1), base);
    } else if (strcmp(var, "PATH") == 0) {
        sprintf(out, "%.*s", (int)(cap - 1), filename ? filename : "");
    } else if (strcmp(var, "NAME") == 0) {
        const char *dot = strrchr(base, '.');
        size_t n = dot ? (size_t)(dot - base) : strlen(base);
        if (n >= cap) n = cap - 1;
        memcpy(out, base, n);
        out[n] = 0;
    } else if (strcmp(var, "GUARD") == 0) {
        size_t i = 0;
        while (base[i] && i + 1 < cap) {
            unsigned char c = (unsigned char)base[i];
            if (c >= 'a' && c <= 'z') out[i] = (char)(c - 32);
            else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) out[i] = (char)c;
            else out[i] = '_';
            i++;
        }
        out[i] = 0;
    } else if (strcmp(var, "DATE") == 0 || strcmp(var, "YEAR") == 0 || strcmp(var, "TIME") == 0) {
        time_t now = time((time_t *)0);
        struct tm *tmv = localtime(&now);
        if (tmv) {
            if (strcmp(var, "DATE") == 0)
                sprintf(out, "%04d-%02d-%02d", tmv->tm_year + 1900, tmv->tm_mon + 1, tmv->tm_mday);
            else if (strcmp(var, "YEAR") == 0)
                sprintf(out, "%04d", tmv->tm_year + 1900);
            else
                sprintf(out, "%02d:%02d", tmv->tm_hour, tmv->tm_min);
        } else {
            if (strcmp(var, "DATE") == 0) sprintf(out, "2026-01-01");
            else if (strcmp(var, "YEAR") == 0) sprintf(out, "2026");
            else sprintf(out, "00:00");
        }
    } else if (strcmp(var, "USER") == 0) {
        const char *u = getenv("USER");
        sprintf(out, "%.*s", (int)(cap - 1), (u && *u) ? u : "Q9");
    } else if (strcmp(var, "LINE") == 0) {
        sprintf(out, "%lu", (unsigned long)(row + 1));
    }
}
static int execute_macro(int idx)
{
    MacroDef m;
    const char *p;
    char indent_buf[64];
    size_t indent_len = 0;
    int has_cursor = 0;
    size_t cur_row = 0, cur_col = 0;
    if (!config_macro_get(idx, &m)) return 0;
    {
        Line *l = &lines[row];
        while (indent_len < l->len && indent_len + 1 < sizeof(indent_buf) &&
               (l->data[indent_len] == ' ' || l->data[indent_len] == '\t')) {
            indent_buf[indent_len] = l->data[indent_len];
            indent_len++;
        }
        indent_buf[indent_len] = 0;
    }
    undo_begin(0, count);
    p = m.body;
    while (*p) {
        if (p[0] == '\\' && p[1]) {
            char ch = p[1];
            p += 2;
            if (ch == 'n') {
                if (!split_line()) { undo_cancel(); message = "Out of memory"; return 0; }
                blk_vcol = 0;
            } else if (ch == 't') {
                char tb = '\t';
                if (!macro_insert_text(&tb, 1)) { undo_cancel(); message = "Out of memory"; return 0; }
            } else {
                if (!macro_insert_text(&ch, 1)) { undo_cancel(); message = "Out of memory"; return 0; }
            }
        } else if (p[0] == '$' && p[1] == '{') {
            const char *end = strchr(p + 2, '}');
            if (end && (size_t)(end - (p + 2)) < 32) {
                char vname[32], vval[128];
                size_t vl = (size_t)(end - (p + 2));
                memcpy(vname, p + 2, vl);
                vname[vl] = 0;
                p = end + 1;
                if (strcmp(vname, "CURSOR") == 0) {
                    has_cursor = 1; cur_row = row; cur_col = col;
                } else {
                    macro_expand_var(vname, vval, sizeof(vval));
                    if (!macro_insert_text(vval, strlen(vval))) { undo_cancel(); message = "Out of memory"; return 0; }
                }
            } else {
                if (!macro_insert_text(p, 1)) { undo_cancel(); message = "Out of memory"; return 0; }
                p++;
            }
        } else if (p[0] == '@' && p[1] == '{') {
            const char *end = strchr(p + 2, '}');
            if (end && (size_t)(end - (p + 2)) < 32) {
                char cmd[32];
                size_t cl = (size_t)(end - (p + 2));
                memcpy(cmd, p + 2, cl);
                cmd[cl] = 0;
                p = end + 1;
                if (strcmp(cmd, "TOP") == 0) { row = 0; col = 0; sync_vcol(); }
                else if (strcmp(cmd, "BOT") == 0) { row = count - 1; col = lines[row].len; sync_vcol(); }
                else if (strcmp(cmd, "BOL") == 0) { col = 0; sync_vcol(); }
                else if (strcmp(cmd, "EOL") == 0) { col = lines[row].len; sync_vcol(); }
                else if (strcmp(cmd, "UP") == 0) { if (row > 0) { row--; col = col_from_visual(&lines[row], blk_vcol); } }
                else if (strcmp(cmd, "DOWN") == 0) { if (row + 1 < count) { row++; col = col_from_visual(&lines[row], blk_vcol); } }
                else if (strcmp(cmd, "LEFT") == 0) { if (col > 0) { col = char_prev(lines[row].data, col); sync_vcol(); } else if (row > 0) { row--; col = lines[row].len; sync_vcol(); } }
                else if (strcmp(cmd, "RIGHT") == 0) { if (col < lines[row].len) { col = char_next(lines[row].data, lines[row].len, col); sync_vcol(); } else if (row + 1 < count) { row++; col = 0; sync_vcol(); } }
                else if (strcmp(cmd, "NL") == 0) { if (!split_line()) { undo_cancel(); return 0; } blk_vcol = 0; }
                else if (strcmp(cmd, "DEL") == 0) {
                    Line *l = &lines[row];
                    if (col < l->len) delete_character(l);
                    else if (row + 1 < count) { join_next(row); sync_vcol(); }
                } else if (strcmp(cmd, "BS") == 0) {
                    Line *l = &lines[row];
                    if (col > 0) { col = char_prev(l->data, col); delete_character(l); }
                    else if (row > 0) { size_t pos = lines[row - 1].len; if (join_next(row - 1)) { row--; col = pos; sync_vcol(); } }
                } else if (strcmp(cmd, "INDENT") == 0) {
                    if (indent_len && !macro_insert_text(indent_buf, indent_len)) { undo_cancel(); return 0; }
                } else if (strcmp(cmd, "COMMENT") == 0) {
                    macro_comment_lines(0);
                } else if (strcmp(cmd, "UNCOMMENT") == 0) {
                    macro_comment_lines(1);
                } else if (strcmp(cmd, "SAVE") == 0) {
                    save_file();
                }
            } else {
                if (!macro_insert_text(p, 1)) { undo_cancel(); message = "Out of memory"; return 0; }
                p++;
            }
        } else {
            if (!macro_insert_text(p, 1)) { undo_cancel(); message = "Out of memory"; return 0; }
            p++;
        }
    }
    if (has_cursor) {
        row = cur_row < count ? cur_row : count - 1;
        col = cur_col <= lines[row].len ? cur_col : lines[row].len;
        sync_vcol();
    }
    modified = 1;
    undo_end(count);
    sprintf(macro_status_msg, "%s: %s", lang_de ? "Makro" : "Macro", m.name);
    message = macro_status_msg;
    return 1;
}
static int escape_key(void)
{
    int a = term_read_timeout(40), b;
    if (a == -2) return 1030; /* standalone ESC */
    if (a < 0) return 0;
    if (a == 27) {
        int sub = term_read();
        if (sub == '[' || sub == 'O') {
            int k = term_read();
            if (k == 'A') return 1021;
            if (k == 'B') return 1022;
            if (k == 'C') return 1023;
            if (k == 'D') return 1024;
            if (k == 'H') return 1025;
            if (k == 'F') return 1026;
        }
        return 0;
    }
    if (a == 'b') return 1024; /* Option+Left on macOS Terminal -> block left */
    if (a == 'f') return 1023; /* Option+Right on macOS Terminal -> block right */
    if (a == 'O') {
        b = term_read();
        if (b == 'A') return 1001;
        if (b == 'B') return 1002;
        if (b == 'C') return 1003;
        if (b == 'D') return 1004;
        if (b == 'H') return 1005;
        if (b == 'F') return 1006;
        if (b == 'R') return 14; /* F3 -> Find Next */
        return 0;
    }
    if (a != '[') return 0;
    b = term_read();
    if (b < 0) return 0;
    if (b == 'A') return 1001;
    if (b == 'B') return 1002;
    if (b == 'C') return 1003;
    if (b == 'D') return 1004;
    if (b == 'H') return 1005;
    if (b == 'F') return 1006;
    if (b == '<') {
        int vals[3];
        int idx = 0, c = 0, steps = 0;
        vals[0] = 0; vals[1] = 0; vals[2] = 0;
        while (steps++ < 32) {
            c = term_read();
            if (c < 0) return 0;
            if (c >= '0' && c <= '9') {
                if (idx < 3 && vals[idx] < 10000) vals[idx] = vals[idx] * 10 + (c - '0');
            } else if (c == ';') {
                if (idx < 2) idx++;
            } else if (c == 'M' || c == 'm') {
                mouse_btn = vals[0];
                mouse_x = vals[1];
                mouse_y = vals[2];
                mouse_release = (c == 'm');
                return 1020;
            } else {
                return 0;
            }
        }
        return 0;
    }
    if (b >= '0' && b <= '9') {
        int num = b - '0', mod = 0, has_semi = 0, c = 0, steps = 0;
        while (steps++ < 16) {
            c = term_read();
            if (c < 0) return 0;
            if (c >= '0' && c <= '9') {
                if (!has_semi && num < 1000) num = num * 10 + (c - '0');
                else if (has_semi && mod < 1000) mod = mod * 10 + (c - '0');
            } else if (c == ';') {
                has_semi = 1;
            } else if (c >= 0x40 && c <= 0x7e) {
                break;
            } else {
                return 0;
            }
        }
        if (!has_semi && c == '~') {
            if (num == 2) return 1007;
            if (num == 3) return 1008;
            if (num == 5) return 1009;
            if (num == 6) return 1010;
            if (num == 1 || num == 7) return 1005;
            if (num == 4 || num == 8) return 1006;
            if (num == 13) return 14; /* F3 -> Find Next */
            if (num == 15) return 1033; /* F5 -> Redraw / Resize */
        }
        if (has_semi && num == 1 && mod == 2) {
            if (c == 'A') return 1011;
            if (c == 'B') return 1012;
            if (c == 'C') return 1013;
            if (c == 'D') return 1014;
            if (c == 'H') return 1015;
            if (c == 'F') return 1016;
        }
        if (has_semi && num == 1 && (mod == 3 || mod == 4 || mod == 9)) {
            if (c == 'A') return 1021;
            if (c == 'B') return 1022;
            if (c == 'C') return 1023;
            if (c == 'D') return 1024;
            if (c == 'H') return 1025;
            if (c == 'F') return 1026;
        }
        if (has_semi && num == 1 && mod == 5) {
            if (c == 'A') return 1009;
            if (c == 'B') return 1010;
            if (c == 'D') return 1005;
            if (c == 'C') return 1006;
        }
    }
    return 0;
}
static void handle_macro_key(int key, int *full_p)
{
    int total = config_macro_count();
    if (macro_edit_mode) {
        if (key == 1030) { macro_edit_mode = 0; *full_p = 1; return; }
        if (key == 9) { macro_field = (macro_field + 1) % 3; return; }
        if (key == 19 || ((key == 13 || key == 10) && macro_field != 2)) {
            if (macro_ed_name[0]) {
                char esc[MACRO_BODY_MAX];
                macro_escape(macro_ed_body, esc, sizeof(esc));
                if (macro_edit_is_new) {
                    int ni = config_macro_add(macro_ed_scope, macro_ed_name, esc);
                    if (ni >= 0) macro_idx = ni;
                } else {
                    config_macro_set(macro_idx, macro_ed_scope, macro_ed_name, esc);
                }
                macro_edit_mode = 0;
                *full_p = 1;
            } else {
                message = lang_de ? "Bitte Namen eingeben" : "Please enter a name";
            }
            return;
        }
        if (macro_field == 1) {
            if (key == 1001) { macro_field = 0; return; }
            if (key == 1002) { macro_field = 2; return; }
            if (key == 1004) macro_ed_scope = (macro_ed_scope + MACRO_SCOPE_COUNT - 1) % MACRO_SCOPE_COUNT;
            else if (key == 1003 || key == ' ') macro_ed_scope = (macro_ed_scope + 1) % MACRO_SCOPE_COUNT;
            return;
        }
        if (macro_field == 0) {
            size_t nl = strlen(macro_ed_name);
            if (macro_name_cur > nl) macro_name_cur = nl;
            if (key == 1002) { macro_field = 1; return; }
            if (key == 1004 && macro_name_cur > 0) { macro_name_cur = char_prev(macro_ed_name, macro_name_cur); return; }
            if (key == 1003 && macro_name_cur < nl) { macro_name_cur = char_next(macro_ed_name, nl, macro_name_cur); return; }
            if (key == 1005) { macro_name_cur = 0; return; }
            if (key == 1006) { macro_name_cur = nl; return; }
            if (key == 127 || key == 8) {
                size_t from = char_prev(macro_ed_name, macro_name_cur);
                memmove(macro_ed_name + from, macro_ed_name + macro_name_cur, nl - macro_name_cur + 1);
                macro_name_cur = from;
            } else if (key == 1008) {
                size_t next = char_next(macro_ed_name, nl, macro_name_cur);
                memmove(macro_ed_name + macro_name_cur, macro_ed_name + next, nl - next + 1);
            } else if (key >= 32 && key <= 255 && key != 127 && key != '|' && nl + 1 < MACRO_NAME_MAX) {
                memmove(macro_ed_name + macro_name_cur + 1, macro_ed_name + macro_name_cur, nl - macro_name_cur + 1);
                macro_ed_name[macro_name_cur++] = (char)key;
            }
            return;
        }
        {
            size_t bl = strlen(macro_ed_body);
            if (macro_body_cur > bl) macro_body_cur = bl;
            if (key == 1004) {
                macro_body_cur = char_prev(macro_ed_body, macro_body_cur);
            } else if (key == 1003) {
                macro_body_cur = char_next(macro_ed_body, bl, macro_body_cur);
            } else if (key == 1005) {
                while (macro_body_cur > 0 && macro_ed_body[macro_body_cur - 1] != '\n') macro_body_cur--;
            } else if (key == 1006) {
                while (macro_body_cur < bl && macro_ed_body[macro_body_cur] != '\n') macro_body_cur++;
            } else if (key == 1001) {
                size_t ls = macro_body_cur, coloff, ps;
                while (ls > 0 && macro_ed_body[ls - 1] != '\n') ls--;
                coloff = macro_body_cur - ls;
                if (ls == 0) { macro_field = 1; return; }
                ps = ls - 1;
                while (ps > 0 && macro_ed_body[ps - 1] != '\n') ps--;
                macro_body_cur = (ps + coloff < ls) ? (ps + coloff) : (ls - 1);
                while (macro_body_cur > ps && is_utf8_cont((unsigned char)macro_ed_body[macro_body_cur])) macro_body_cur--;
            } else if (key == 1002) {
                size_t ls = macro_body_cur, le = macro_body_cur, coloff, ns, ne;
                while (ls > 0 && macro_ed_body[ls - 1] != '\n') ls--;
                while (le < bl && macro_ed_body[le] != '\n') le++;
                coloff = macro_body_cur - ls;
                if (le < bl) {
                    ns = le + 1; ne = ns;
                    while (ne < bl && macro_ed_body[ne] != '\n') ne++;
                    macro_body_cur = (ns + coloff <= ne) ? (ns + coloff) : ne;
                    while (macro_body_cur > ns && is_utf8_cont((unsigned char)macro_ed_body[macro_body_cur])) macro_body_cur--;
                }
            } else if (key == 127 || key == 8) {
                size_t from = char_prev(macro_ed_body, macro_body_cur);
                memmove(macro_ed_body + from, macro_ed_body + macro_body_cur, bl - macro_body_cur + 1);
                macro_body_cur = from;
            } else if (key == 1008) {
                size_t next = char_next(macro_ed_body, bl, macro_body_cur);
                memmove(macro_ed_body + macro_body_cur, macro_ed_body + next, bl - next + 1);
            } else if ((key == 13 || key == 10) && bl + 1 < MACRO_BODY_MAX) {
                memmove(macro_ed_body + macro_body_cur + 1, macro_ed_body + macro_body_cur, bl - macro_body_cur + 1);
                macro_ed_body[macro_body_cur++] = '\n';
            } else if (key >= 32 && key <= 255 && key != 127 && bl + 1 < MACRO_BODY_MAX) {
                memmove(macro_ed_body + macro_body_cur + 1, macro_ed_body + macro_body_cur, bl - macro_body_cur + 1);
                macro_ed_body[macro_body_cur++] = (char)key;
            }
        }
        return;
    }
    if (key == 1030) { macro_open = 0; *full_p = 1; return; }
    if (key == 1001 && total > 0) { macro_idx = (macro_idx + total - 1) % total; return; }
    if (key == 1002 && total > 0) { macro_idx = (macro_idx + 1) % total; return; }
    if ((key == 13 || key == 10) && total > 0) {
        macro_open = 0;
        execute_macro(macro_idx);
        *full_p = 1; return;
    }
    if ((key == 'e' || key == 'E') && total > 0) {
        MacroDef md;
        if (config_macro_get(macro_idx, &md)) {
            macro_ed_scope = md.scope;
            strcpy(macro_ed_name, md.name);
            macro_unescape(md.body, macro_ed_body, sizeof(macro_ed_body));
            macro_name_cur = strlen(macro_ed_name);
            macro_body_cur = 0;
            macro_body_top = 0;
            macro_edit_is_new = 0;
            macro_edit_mode = 1;
            macro_field = 2;
            *full_p = 1;
        }
        return;
    }
    if ((key == 'n' || key == 'N') && total < MACRO_MAX) {
        macro_ed_scope = syntax_mode;
        macro_ed_name[0] = 0;
        macro_ed_body[0] = 0;
        macro_name_cur = 0;
        macro_body_cur = 0;
        macro_body_top = 0;
        macro_edit_is_new = 1;
        macro_edit_mode = 1;
        macro_field = 0;
        *full_p = 1;
        return;
    }
    if ((key == 'd' || key == 'D') && total > 0) {
        config_macro_delete(macro_idx);
        if (macro_idx >= config_macro_count() && macro_idx > 0) macro_idx--;
        *full_p = 1;
        return;
    }
    if (key == 'r' || key == 'R') {
        config_init_macros();
        macro_idx = 0; macro_top = 0;
        message = lang_de ? "Standard-Makros geladen" : "Default macros restored";
        *full_p = 1;
        return;
    }
    if (key == 's' || key == 'S') {
        if (config_save(show_numbers, lang_de)) {
            message = lang_de ? "Konfig gespeichert" : "Config saved";
        } else {
            message = lang_de ? "Speichern fehlgeschlagen" : "Config save failed";
        }
        macro_open = 0; *full_p = 1;
    }
}
int main(int argc, char **argv)
{
    int full = 1, dirty = 0, quit_pending = 0, running = 1, skip = 0;
    if (argc != 2) { fprintf(stderr, "Usage: qe filename\n"); return 1; }
    filename = argv[1];
    init_language();
    config_apply_theme(0);
    config_init_macros();
    config_load(&show_numbers, &lang_de);
    syntax_mode = syntax_detect(filename);
    wrap_width = config_wrap_width(syntax_mode);
    if (!load_file()) { fprintf(stderr, "qe: %s\n", *message ? message : "Out of memory"); return 1; }
    if (term_open()) { fprintf(stderr, "qe: cannot configure terminal\n"); return 1; }
    printf("\033[2J\033[?1000h\033[?1002h\033[?1006h");
    draw(1, 0); full = 0;
    while (running) {
        int key;
        Line *l;
        if ((unread_key < 0 && !term_ready()) || skip >= 4096) { draw(full, dirty); full = dirty = 0; skip = 0; }
        else skip++;
        if (unread_key >= 0) { key = unread_key; unread_key = -1; }
        else key = term_read();
        if (key < 0) break;
        if (key == 27) { key = escape_key(); if (key == 0) continue; }
        message = "";
        if (macro_open) {
            handle_macro_key(key, &full);
            continue;
        }
        if (color_open) {
            ColorSlot cs;
            config_get_slot(color_idx, &cs);
            if (key == 1030) { color_open = 0; full = 1; continue; }
            if (key == 1001) { color_idx = (color_idx + CLR_COUNT - 1) % CLR_COUNT; continue; }
            if (key == 1002) { color_idx = (color_idx + 1) % CLR_COUNT; continue; }
            if (key == 1004) { config_set_slot(color_idx, palette_next(cs.fg, -1), cs.bg, cs.bold); full = 1; continue; }
            if (key == 1003) { config_set_slot(color_idx, palette_next(cs.fg, 1), cs.bg, cs.bold); full = 1; continue; }
            if (key == '-' || key == 'B') { config_set_slot(color_idx, cs.fg, palette_next(cs.bg, -1), cs.bold); full = 1; continue; }
            if (key == '+' || key == '=' || key == 'b') { config_set_slot(color_idx, cs.fg, palette_next(cs.bg, 1), cs.bold); full = 1; continue; }
            if (key == ' ' || key == 'f' || key == 'F') { config_set_slot(color_idx, cs.fg, cs.bg, !cs.bold); full = 1; continue; }
            if (key == 't' || key == 'T') { config_apply_theme(config_theme_index() + 1); full = 1; continue; }
            if (key == 's' || key == 'S' || key == 13 || key == 10) {
                if (config_save(show_numbers, lang_de)) {
                    message = lang_de ? "Konfig gespeichert" : "Config saved";
                } else {
                    message = lang_de ? "Speichern fehlgeschlagen" : "Config save failed";
                }
                color_open = 0; full = 1; continue;
            }
            continue;
        }
        if (wrap_mode) {
            if (key == 1030) { wrap_mode = 0; full = 1; continue; }
            if (key == 13 || key == 10) {
                int v = 0;
                size_t k;
                for (k = 0; k < wrap_len; k++) v = v * 10 + (wrap_buf[k] - '0');
                if (v > 500) v = 500;
                wrap_width = v;
                config_set_wrap_width(syntax_mode, v);
                config_save(show_numbers, lang_de);
                blk_vcol = clamp_wrap_vcol(blk_vcol);
                col = col_from_visual(&lines[row], blk_vcol);
                wrap_mode = 0;
                full = 1;
                continue;
            }
            if (key == 127 || key == 8) {
                if (wrap_len) wrap_len--;
                continue;
            }
            if (key >= '0' && key <= '9' && wrap_len < 3) {
                wrap_buf[wrap_len++] = (char)key;
            }
            continue;
        }
        if (find_mode) {
            if (key == 1030) {
                find_mode = 0; full = 1; continue;
            }
            if (key == 13 || key == 10) {
                find_mode = 0;
                do_find(0);
                full = 1; continue;
            }
            if (key == 127 || key == 8) {
                find_len = char_prev(find_buf, find_len);
                continue;
            }
            if (key >= 32 && key <= 255) {
                if (find_len + 1 < sizeof(find_buf)) find_buf[find_len++] = (char)key;
                continue;
            }
            continue;
        }
        if (menu_open) {
            if (key == 1030) { menu_open = 0; full = 1; continue; }
            if (key == 1004) { menu_idx = (menu_idx + MENU_COUNT - 1) % MENU_COUNT; menu_item = 0; full = 1; continue; }
            if (key == 1003) { menu_idx = (menu_idx + 1) % MENU_COUNT; menu_item = 0; full = 1; continue; }
            if (key == 1001) {
                int n = menu_item_count(menu_idx);
                menu_item = (menu_item + n - 1) % n;
                continue;
            }
            if (key == 1002) {
                int n = menu_item_count(menu_idx);
                menu_item = (menu_item + 1) % n;
                continue;
            }
            if (key == 13 || key == 10) {
                key = menu_item_key(menu_idx, menu_item);
                menu_open = 0; full = 1;
            } else if (key == 1020 && !mouse_release && mouse_btn == 0) {
                if (mouse_y == 1) {
                    int m, hit = -1;
                    for (m = 0; m < MENU_COUNT; m++) {
                        int x0 = menu_x(m), x1 = x0 + utf8_cols(menu_title(m));
                        if (mouse_x >= x0 && mouse_x < x1) { hit = m; break; }
                    }
                    if (hit >= 0) { menu_idx = hit; menu_item = 0; full = 1; }
                    else { menu_open = 0; full = 1; }
                    continue;
                } else {
                    int x = menu_x(menu_idx), n = menu_item_count(menu_idx);
                    if (x + MENU_BOX_W + 1 > cols) x = cols > MENU_BOX_W + 1 ? cols - MENU_BOX_W - 1 : 1;
                    if (mouse_x >= x && mouse_x < x + MENU_BOX_W && mouse_y >= 3 && mouse_y < 3 + n) {
                        key = menu_item_key(menu_idx, mouse_y - 3);
                        menu_open = 0; full = 1;
                    } else {
                        menu_open = 0; full = 1;
                        continue;
                    }
                }
            } else if (key == 1020) {
                continue;
            } else {
                continue;
            }
        } else if (key == 1030) {
            term_refresh_size();
            menu_open = 1; menu_item = 0; full = 1; continue;
        } else if (key == 1020 && !mouse_release && mouse_btn == 0 && mouse_y == 1) {
            int m, hit = -1;
            term_refresh_size();
            for (m = 0; m < MENU_COUNT; m++) {
                int x0 = menu_x(m), x1 = x0 + utf8_cols(menu_title(m));
                if (mouse_x >= x0 && mouse_x < x1) { hit = m; break; }
            }
            if (hit >= 0) { menu_open = 1; menu_idx = hit; menu_item = 0; full = 1; }
            else { printf("\033[2J"); full = 1; }
            continue;
        } else if (key == 1020 && !mouse_release && mouse_btn == 0 && (mouse_y >= rows || mouse_x > cols)) {
            term_refresh_size();
            printf("\033[2J");
            full = 1;
            continue;
        }
        if (key != 17) quit_pending = 0;
        l = &lines[row];
        if (key == 1031) {
            sel_active = 0; sel_sticky = 0; sel_pinned = 0; find_hl = 0;
            message = lang_de ? "Auswahl aufgehoben" : "Selection cleared";
            full = 1;
        } else if (key == 1032) {
            lang_de = !lang_de;
            message = lang_de ? "Sprache: Deutsch" : "Language: English";
            full = 1;
        } else if (key == 1033 || key == 18 || key == 23) {
            term_refresh_size();
            printf("\033[2J");
            full = 1;
        } else if (key == 1034) {
            export_ansi();
            full = 1;
        } else if (key >= 1040 && key < 1044) {
            syntax_mode = key - 1040;
            wrap_width = config_wrap_width(syntax_mode);
            blk_vcol = clamp_wrap_vcol(blk_vcol);
            col = col_from_visual(&lines[row], blk_vcol);
            full = 1;
        } else if (key == 1048) {
            wrap_len = (size_t)sprintf(wrap_buf, "%d", wrap_width);
            wrap_mode = 1;
        } else if (key == 1049) {
            if (wrap_width <= 0) {
                message = lang_de ? "Umbruch ist Aus" : "Wrap is Off";
            } else {
                size_t added = 0;
                undo_begin(row, 1);
                while (auto_wrap_line()) added++;
                if (added) { modified = 1; full = 1; undo_end(1 + added); }
                else undo_cancel();
            }
        } else if (key >= 1050 && key < 1050 + THEME_COUNT) {
            config_apply_theme(key - 1050);
            message = config_theme_name(config_theme_index());
            full = 1;
        } else if (key == 1037) {
            color_open = 1; color_idx = 0; full = 1;
        } else if (key == 1038) {
            macro_open = 1; macro_edit_mode = 0; full = 1;
        } else if (key == 1039) {
            if (!sel_active) {
                message = lang_de ? "Keine Auswahl markiert" : "No selection active";
            } else if (config_macro_count() >= MACRO_MAX) {
                message = lang_de ? "Makro-Liste voll" : "Macro list full";
            } else if (copy_selection()) {
                size_t cl = clip_len < MACRO_BODY_MAX - 1 ? clip_len : MACRO_BODY_MAX - 1;
                memcpy(macro_ed_body, clip_data, cl);
                macro_ed_body[cl] = 0;
                macro_ed_scope = syntax_mode;
                macro_ed_name[0] = 0;
                macro_name_cur = 0;
                macro_body_cur = 0;
                macro_body_top = 0;
                macro_edit_is_new = 1;
                macro_edit_mode = 1;
                macro_field = 0;
                macro_open = 1;
                full = 1;
            }
        } else if (key == 16) {
            menu_open = 1; menu_idx = 6; menu_item = 0; full = 1;
        } else if (key >= 2000 && key < 2000 + MACRO_MAX) {
            execute_macro(key - 2000);
            full = 1;
        } else if (key == 17) {
            if (modified && !quit_pending) { message = "Unsaved changes: ^Q again to discard"; quit_pending = 1; }
            else running = 0;
        } else if (key == 19) { save_file(); full = 1; }
        else if (key == 26) { if (do_undo()) full = 1; }
        else if (key == 25) { if (do_redo()) full = 1; }
        else if (key == 6) { find_mode = 1; }
        else if (key == 14) { if (do_find(1)) full = 1; }
        else if (key == 1) { sel_active = 1; sel_sticky = 0; sel_pinned = 0; sel_row = 0; sel_col = 0; row = count - 1; col = lines[row].len; full = 1; }
        else if (key == 3) { copy_selection(); if (sel_sticky) { sel_erow = row; sel_ecol = col; sel_evcol = blk_vcol; sel_sticky = 0; sel_pinned = 1; } }
        else if (key == 24) {
            size_t before_cnt = count;
            undo_begin(0, count);
            if (copy_selection() && delete_selection()) {
                undo_end(count);
                full = 1; message = "Cut";
            } else {
                (void)before_cnt;
                undo_cancel();
            }
        }
        else if (key == 22) {
            undo_begin(0, count);
            if (paste_clipboard()) { undo_end(count); full = 1; }
            else undo_cancel();
        }
        else if (key == 1007 || key == 15) insert = !insert;
        else if (key == 5 || key == 11 || key == 20) {
            int want = (key == 11) ? 2 : 1;
            if (sel_active && sel_sticky) {
                if (sel_active == 1 && sel_row == row && sel_col == col) {
                    sel_active = 0; sel_sticky = 0; sel_pinned = 0; message = "Select off";
                } else {
                    sel_erow = row; sel_ecol = col; sel_evcol = blk_vcol;
                    if (sel_active == 2) col = col_from_visual(&lines[row], blk_vcol);
                    sel_sticky = 0; sel_pinned = 1;
                    message = sel_active == 2 ? "Block set" : "Selection set";
                }
            } else if (sel_active) {
                sel_active = 0; sel_sticky = 0; sel_pinned = 0;
                message = "Selection cleared";
            } else {
                begin_selection(want); sel_sticky = 1;
                message = want == 2 ? "Block mode" : "Select mode";
            }
            full = 1;
        }
        else if (key == 12) { show_numbers = !show_numbers; full = 1; }
        else if (key == 1020) {
            int text_rows = rows > 2 ? rows - 2 : 1;
            int rc = right_border_col();
            if (mouse_release && sb_dragging) {
                sb_dragging = 0;
            } else if (!mouse_release && ((mouse_btn == 0 && mouse_x == rc && mouse_y >= 2 && mouse_y < rows) ||
                       (mouse_btn == 32 && sb_dragging))) {
                sb_dragging = 1;
                if (count > (size_t)text_rows) {
                    size_t max_top = count - (size_t)text_rows;
                    int rel = mouse_y - 2;
                    if (rel < 0) rel = 0;
                    if (rel >= text_rows) rel = text_rows - 1;
                    top = text_rows > 1 ? (size_t)(((unsigned long)rel * (unsigned long)max_top) / (unsigned long)(text_rows - 1)) : 0;
                    if (top > max_top) top = max_top;
                    if (row < top) { row = top; col = col_from_visual(&lines[row], blk_vcol); }
                    else if (row >= top + (size_t)text_rows) { row = top + (size_t)(text_rows - 1); col = col_from_visual(&lines[row], blk_vcol); }
                    full = 1;
                }
            } else if (mouse_btn == 64) {
                size_t step = 3;
                top = top > step ? top - step : 0;
                if (row >= top + (size_t)text_rows) {
                    row = top + (size_t)(text_rows - 1);
                    col = col_from_visual(&lines[row], blk_vcol);
                }
            } else if (mouse_btn == 65) {
                size_t step = 3;
                size_t max_top = count > (size_t)text_rows ? count - (size_t)text_rows : 0;
                top = top + step < max_top ? top + step : max_top;
                if (row < top) {
                    row = top;
                    col = col_from_visual(&lines[row], blk_vcol);
                }
            } else if (mouse_btn == 66) {
                left = left > 8 ? left - 8 : 0;
                full = 1;
            } else if (mouse_btn == 67) {
                int max_tc = cols - gutter_width() - 1;
                size_t max_left = (wrap_width > 0 && max_tc > 0 && wrap_width > max_tc) ? (size_t)(wrap_width - max_tc) : (size_t)100000;
                left += 8;
                if (wrap_width > 0 && left > max_left) left = max_left;
                full = 1;
            } else if (mouse_y >= 2 && mouse_y < rows) {
                size_t nr = top + (size_t)(mouse_y - 2);
                int g = gutter_width();
                size_t tv = clamp_wrap_vcol(left + (size_t)(mouse_x > g ? mouse_x - 1 - g : 0));
                if (nr >= count) nr = count - 1;
                if (mouse_release) {
                    if (sel_active == 1) {
                        if (sel_row == row && sel_col == col) {
                            sel_active = 0; sel_sticky = 0; sel_pinned = 0;
                        } else {
                            sel_erow = row; sel_ecol = col; sel_sticky = 0; sel_pinned = 1;
                            message = "Selection set";
                        }
                        full = 1;
                    } else if (sel_active == 2) {
                        sel_erow = row; sel_evcol = blk_vcol;
                        col = col_from_visual(&lines[row], blk_vcol);
                        sel_sticky = 0; sel_pinned = 1;
                        message = "Block set";
                        full = 1;
                    }
                } else if (mouse_btn == 0) {
                    if (sel_active) full = 1;
                    row = nr; blk_vcol = tv; col = col_from_visual(&lines[row], tv);
                    sel_active = 1; sel_sticky = 0; sel_pinned = 0;
                    sel_row = row; sel_col = col;
                } else if (mouse_btn == 32) {
                    if (sel_active != 1 || sel_pinned) begin_selection(1);
                    row = nr; blk_vcol = tv; col = col_from_visual(&lines[row], tv);
                    full = 1;
                } else if (mouse_btn == 2 || mouse_btn == 8) {
                    row = nr; blk_vcol = tv; col = col_from_visual(&lines[row], tv);
                    sel_active = 2; sel_sticky = 0; sel_pinned = 0;
                    sel_row = row; sel_vcol = tv;
                    full = 1;
                } else if (mouse_btn == 34 || mouse_btn == 40) {
                    if (sel_active != 2 || sel_pinned) {
                        sel_active = 2; sel_pinned = 0; sel_sticky = 0;
                        sel_row = row; sel_vcol = visual_col(&lines[row], col);
                    }
                    row = nr; blk_vcol = tv; col = col_from_visual(&lines[row], tv);
                    full = 1;
                }
            }
        } else if ((key >= 1011 && key <= 1016) || (key >= 1021 && key <= 1026)) {
            int mode = key >= 1021 ? 2 : 1;
            int base = key >= 1021 ? key - 10 : key;
            begin_selection(mode);
            if (mode == 2) sel_sticky = 1;
            if (base == 1011 && row) { row--; col = col_from_visual(&lines[row], blk_vcol); }
            else if (base == 1012 && row + 1 < count) { row++; col = col_from_visual(&lines[row], blk_vcol); }
            else if (base == 1013) {
                if (col < l->len) {
                    size_t next = char_next(l->data, l->len, col), nv = visual_col(l, next);
                    if (wrap_width <= 0 || nv < (size_t)wrap_width) { col = next; sync_vcol(); }
                } else if (wrap_width <= 0 || blk_vcol + 1 < (size_t)wrap_width) {
                    blk_vcol++;
                }
            } else if (base == 1014) {
                size_t end_v = visual_col(l, l->len);
                if (blk_vcol > end_v) blk_vcol--;
                else if (col) { col = char_prev(l->data, col); sync_vcol(); }
                else if (mode == 1 && row) { row--; col = lines[row].len; sync_vcol(); }
            } else if (base == 1015) { col = 0; blk_vcol = 0; }
            else if (base == 1016) { col = l->len; sync_vcol(); }
            full = 1;
        } else if (key == 1001 || key == 1002 || key == 1003 || key == 1004 ||
                   key == 1005 || key == 1006 || key == 1009 || key == 1010 ||
                   key == 21 || key == 4) {
            if (sel_active && !sel_sticky && !sel_pinned) { sel_active = 0; full = 1; }
            if (key == 1001 && row) { row--; col = col_from_visual(&lines[row], blk_vcol); }
            else if (key == 1002 && row + 1 < count) { row++; col = col_from_visual(&lines[row], blk_vcol); }
            else if (key == 1003) {
                if (col < l->len) {
                    size_t next = char_next(l->data, l->len, col), nv = visual_col(l, next);
                    if (wrap_width <= 0 || nv < (size_t)wrap_width) { col = next; sync_vcol(); }
                } else if (wrap_width <= 0 || blk_vcol + 1 < (size_t)wrap_width) {
                    blk_vcol++;
                }
            } else if (key == 1004) {
                size_t end_v = visual_col(l, l->len);
                if (blk_vcol > end_v) blk_vcol--;
                else if (col) { col = char_prev(l->data, col); sync_vcol(); }
                else if (sel_active != 2 && row) { row--; col = lines[row].len; sync_vcol(); }
            } else if (key == 1005) { col = 0; blk_vcol = 0; }
            else if (key == 1006) { col = l->len; sync_vcol(); }
            else if (key == 1009 || key == 21) {
                size_t page = (size_t)(rows > 3 ? rows - 3 : 1);
                row = row > page ? row - page : 0;
                col = col_from_visual(&lines[row], blk_vcol);
            } else if (key == 1010 || key == 4) {
                size_t page = (size_t)(rows > 3 ? rows - 3 : 1);
                row = row + page < count ? row + page : count - 1;
                col = col_from_visual(&lines[row], blk_vcol);
            }
            if (sel_active && sel_sticky) full = 1;
        } else if (key == 13 || key == 10) {
            if (sel_active && !sel_pinned) {
                undo_begin(0, count);
                delete_selection();
                if (split_line()) { blk_vcol = 0; undo_end(count); modified = 1; full = 1; }
                else { undo_cancel(); message = "Out of memory"; }
            } else {
                undo_begin(row, 1);
                if (split_line()) { blk_vcol = 0; undo_end(2); modified = 1; full = 1; }
                else { undo_cancel(); message = "Out of memory"; }
            }
        } else if (key == 127 || key == 8) {
            if (sel_active) {
                undo_begin(0, count);
                if (delete_selection()) { undo_end(count); full = 1; }
                else undo_cancel();
            } else if (blk_vcol > visual_col(l, l->len)) {
                blk_vcol--;
            } else if (col) {
                undo_begin(row, 1);
                col = char_prev(l->data, col);
                delete_character(l); modified = dirty = 1;
                undo_end(1);
            } else if (row) {
                size_t pos = lines[row - 1].len;
                undo_begin(row - 1, 2);
                if (join_next(row - 1)) { row--; col = pos; sync_vcol(); undo_end(1); modified = full = 1; }
                else { undo_cancel(); message = "Out of memory"; }
            }
        } else if (key == 1008) {
            if (sel_active) {
                undo_begin(0, count);
                if (delete_selection()) { undo_end(count); full = 1; }
                else undo_cancel();
            } else if (col < l->len) {
                undo_begin(row, 1);
                delete_character(l); modified = dirty = 1;
                undo_end(1);
            } else if (row + 1 < count) {
                undo_begin(row, 2);
                if (join_next(row)) { sync_vcol(); undo_end(1); modified = full = 1; }
                else { undo_cancel(); message = "Out of memory"; }
            }
        } else if (key == 9 || (key >= 32 && key <= 255)) {
            char typed[UTF8_MAX];
            size_t typed_len = read_character(key, typed);
            if (sel_active && !sel_pinned) {
                undo_begin(0, count);
                if (delete_selection()) { l = &lines[row]; full = 1; }
                if (!pad_to_vcol(l, blk_vcol)) { undo_cancel(); message = "Out of memory"; }
                else if (type_character(l, typed, typed_len)) { modified = dirty = 1; while (auto_wrap_line()) full = 1; undo_end(count); }
                else { undo_cancel(); message = "Out of memory"; }
            } else {
                size_t added = 0;
                undo_begin(row, 1);
                if (!pad_to_vcol(l, blk_vcol)) { undo_cancel(); message = "Out of memory"; }
                else if (type_character(l, typed, typed_len)) { modified = dirty = 1; while (auto_wrap_line()) { added++; full = 1; } undo_end(1 + added); }
                else { undo_cancel(); message = "Out of memory"; }
            }
        }
    }
    printf("\033[?1006l\033[?1002l\033[?1000l\033[r\033[0m\033[?25h\033[2J\033[H"); fflush(stdout);
    if (term_close()) { fprintf(stderr, "qe: cannot restore terminal\n"); return 1; }
    return 0;
}
