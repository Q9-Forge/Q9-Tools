/* qe: a small line-oriented editor for ANSI terminals. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "terminal.h"

typedef struct { char *data; size_t len, cap; int eol; } Line;
typedef struct {
    const char *menu;
    const char *status;
    const char *gutter;
    const char *gutter_cur;
    const char *selection;
} Theme;
static Theme theme = { "\033[7m", "\033[7m", "\033[7m", "\033[44;97m", "\033[46;30m" };
static Line *lines;
static size_t count, capacity, row, col, top, left, prev_row;
static int rows = 24, cols = 80, insert = 1, modified, default_eol = 1, show_numbers;
static int sel_active; /* 0 = none, 1 = stream, 2 = block */
static int sel_sticky; /* 1 = actively dragging with arrows */
static int sel_pinned; /* 1 = frozen selection, stays while cursor moves */
static size_t sel_row, sel_col, sel_vcol, blk_vcol;
static size_t sel_erow, sel_ecol, sel_evcol;
static char *clip_data;
static size_t clip_len, clip_cap;
static int clip_block;
static int mouse_btn, mouse_x, mouse_y, mouse_release;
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
    size_t n = l->cap ? l->cap : 32;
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
        n = capacity ? capacity * 2 : 32;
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
static int is_utf8_cont(unsigned char c)
{
    return (c & 0xc0) == 0x80;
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
static void begin_selection(int mode)
{
    if (sel_active != mode || sel_pinned) {
        sel_active = mode;
        sel_pinned = 0;
        sel_row = row;
        sel_col = col;
        sel_vcol = visual_col(&lines[row], col);
        blk_vcol = sel_vcol;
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
static void draw_gutter(size_t index)
{
    char mark = (left > 0 && index < count && lines[index].len > 0) ? '<' : ' ';
    out_str(index == row ? theme.gutter_cur : theme.gutter);
    if (show_numbers) {
        if (index < count) {
            unsigned long num = (unsigned long)(index + 1);
            char digits[12];
            int n = 0, pad;
            do { digits[n++] = (char)('0' + num % 10); num /= 10; } while (num);
            for (pad = 4 - n; pad > 0; pad--) out_char(' ');
            if (n > 4) n = 4;
            while (n) out_char(digits[--n]);
            out_char(mark);
        } else {
            out_str("   ~ ");
        }
    } else {
        out_char(mark);
    }
    out_str("\033[0m");
}
static void draw_line(size_t index, int screenrow)
{
    size_t i, v = 0, sr = 0, sc = 0, er = 0, ec = 0, sv = 0, ev = 0;
    int printed = 0, has_sel = 0, has_blk = 0, has_whole = 0, in_sel = 0;
    size_t sel_s = 0, sel_e = 0;
    int text_cols = cols - gutter_width();
    if (text_cols < 1) text_cols = 1;
    position(screenrow, 1);
    draw_gutter(index);
    if (index < count) {
        Line *l = &lines[index];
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
            if (c >= 0x80) {
                while (seq_end < l->len && is_utf8_cont((unsigned char)l->data[seq_end])) seq_end++;
            }
            if (c == '\t') {
                size_t width = 8 - v % 8;
                size_t j;
                for (j = 0; j < width && printed < text_cols; j++, v++) {
                    if (v >= left) {
                        int want = has_blk ? (v >= sv && v < ev ? 1 : 0) : want_stream;
                        if (want && !in_sel) { out_str(theme.selection); in_sel = 1; }
                        else if (!want && in_sel) { out_str("\033[0m"); in_sel = 0; }
                        out_char(' ');
                        printed++;
                    }
                }
            } else {
                if (v >= left) {
                    int want = has_blk ? (v >= sv && v < ev ? 1 : 0) : want_stream;
                    if (want && !in_sel) { out_str(theme.selection); in_sel = 1; }
                    else if (!want && in_sel) { out_str("\033[0m"); in_sel = 0; }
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
            if (!in_sel) { out_str(theme.selection); in_sel = 1; }
            while (printed < text_cols) { out_char(' '); printed++; }
        } else if (has_blk && ev > v) {
            while (v < ev && printed < text_cols) {
                if (v >= left) {
                    int want = v >= sv && v < ev;
                    if (want && !in_sel) { out_str(theme.selection); in_sel = 1; }
                    else if (!want && in_sel) { out_str("\033[0m"); in_sel = 0; }
                    out_char(' ');
                    printed++;
                }
                v++;
            }
        } else if (has_sel && index < er && printed < text_cols && v >= left) {
            if (!in_sel) { out_str(theme.selection); in_sel = 1; }
            out_char(' ');
            printed++;
        }
        if (in_sel) out_str("\033[0m");
    }
    out_str("\033[K");
}
static void draw(int full, int line_dirty)
{
    int i, nr, nc, hscrolled = 0, gutter, text_cols;
    size_t old_top = top;
    size_t old_left = left;
    size_t v = (sel_active == 2 && !sel_pinned) ? blk_vcol : visual_col(&lines[row], col);
    term_size(&nr, &nc);
    if (nr < 3) nr = 3;
    if (nc < 10) nc = 10;
    if (nr != rows || nc != cols) { rows = nr; cols = nc; full = 1; }
    gutter = gutter_width();
    text_cols = cols - gutter;
    if (text_cols < 1) text_cols = 1;
    if (row < top) top = row;
    if (row >= top + (size_t)(rows - 2)) top = row - (size_t)(rows - 3);
    {
        size_t hstep = (size_t)(text_cols / 4);
        if (hstep < 8) hstep = 8;
        if (hstep > (size_t)text_cols) hstep = (size_t)text_cols;
        if (v < left) {
            left = v > hstep ? v - hstep : 0;
            hscrolled = 1;
        } else if (v >= left + (size_t)text_cols) {
            left = v - (size_t)text_cols + hstep;
            hscrolled = 1;
        }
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
        } else if (old_top > top && old_top - top <= 4 && (size_t)text_rows > old_top - top) {
            int step = (int)(old_top - top);
            scroll_region(2, rows - 1);
            position(2, 1);
            for (i = 0; i < step; i++) out_str("\033M");
            out_str("\033[r");
            for (i = 0; i < step; i++) draw_line(top + (size_t)i, 2 + i);
        } else {
            full = 1;
        }
    }
    if (full) {
        const char *menu = " qe  ^S Save  ^Q Quit  ^E Sel  ^K Blk  ^C/^X/^V Clip  ^L Lines ";
        position(1, 1); out_str(theme.menu);
        for (i = 0; i < cols; i++) {
            if (*menu) out_char(*menu++); else out_char(' ');
        }
        out_str("\033[0m");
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
    position(rows, 1);
    out_str(theme.status); out_str("\033[K");
    {
        int used = 0;
        for (i = 0; i < 30 && filename[i] && used < cols - 1; i++, used++) out_char(filename[i]);
        if (cols >= 50) {
            unsigned long r1 = (unsigned long)(row + 1), c1 = (unsigned long)(((sel_active == 2 && !sel_pinned) ? blk_vcol : col) + 1), t;
            if (modified) { out_str(" *"); used += 2; }
            out_str("  "); used += 2;
            put_number(r1); t = r1; do { used++; t /= 10; } while (t);
            out_char(':'); used++;
            put_number(c1); t = c1; do { used++; t /= 10; } while (t);
            out_str("  "); used += 2;
            if (insert) out_str("INS  "); else out_str("OVR  ");
            used += 5;
            if (sel_active == 1) { out_str(sel_sticky ? "SEL* " : "SEL  "); used += 5; }
            else if (sel_active == 2 && sel_vcol == (sel_pinned ? sel_evcol : blk_vcol)) { out_str(sel_sticky ? "LIN* " : "LINE "); used += 5; }
            else if (sel_active == 2) { out_str(sel_sticky ? "BLK* " : "BLK  "); used += 5; }
            for (i = 0; message[i] && used < cols; i++, used++) out_char(message[i]);
        }
    }
    out_str("\033[0m");
    position((int)(row - top) + 2, (int)(v - left) + 1 + gutter);
    out_str("\033[?25h");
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
static int join_next(size_t at)
{
    Line *a = &lines[at], *b = &lines[at + 1];
    if (!reserve_line(a, a->len + b->len)) return 0;
    if (b->len) memcpy(a->data + a->len, b->data, b->len);
    a->len += b->len; a->eol = b->eol; free(b->data);
    memmove((char *)b, (char *)(b + 1), (count - at - 2) * sizeof(Line)); count--;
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
    row = sr; col = sc; sel_active = 0; sel_sticky = 0; sel_pinned = 0; modified = 1;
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
        size_t end = at + len;
        if (end > l->len) {
            if (!reserve_line(l, end)) return 0;
            l->len = end;
        }
        memcpy(l->data + at, src, len);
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
        size_t target_v = visual_col(&lines[row], col);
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
    } else {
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
    }
    modified = 1; message = clip_block ? "Pasted block" : "Pasted";
    return 1;
}
static int escape_key(void)
{
    int a = term_read(), b;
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
int main(int argc, char **argv)
{
    int full = 1, dirty = 0, quit_pending = 0, running = 1;
    if (argc != 2) { fprintf(stderr, "Usage: qe filename\n"); return 1; }
    filename = argv[1];
    if (!load_file()) { fprintf(stderr, "qe: %s\n", *message ? message : "Out of memory"); return 1; }
    if (term_open()) { fprintf(stderr, "qe: cannot configure terminal\n"); return 1; }
    printf("\033[2J\033[?1000h\033[?1002h\033[?1006h");
    while (running) {
        int key;
        Line *l;
        draw(full, dirty); full = dirty = 0;
        key = term_read();
        if (key < 0) break;
        if (key == 27) { key = escape_key(); if (key == 0) continue; }
        message = "";
        if (key != 17) quit_pending = 0;
        l = &lines[row];
        if (key == 17) {
            if (modified && !quit_pending) { message = "Unsaved changes: ^Q again to discard"; quit_pending = 1; }
            else running = 0;
        } else if (key == 19) { save_file(); full = 1; }
        else if (key == 1) { sel_active = 1; sel_sticky = 0; sel_pinned = 0; sel_row = 0; sel_col = 0; row = count - 1; col = lines[row].len; full = 1; }
        else if (key == 3) { copy_selection(); if (sel_sticky) { sel_erow = row; sel_ecol = col; sel_evcol = blk_vcol; sel_sticky = 0; sel_pinned = 1; } }
        else if (key == 24) { if (copy_selection() && delete_selection()) { full = 1; message = "Cut"; } }
        else if (key == 22) { if (paste_clipboard()) full = 1; }
        else if (key == 1007) insert = !insert;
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
            if (mouse_btn == 64) {
                row = row > 3 ? row - 3 : 0;
                if (col > lines[row].len) col = lines[row].len;
            } else if (mouse_btn == 65) {
                row = row + 3 < count ? row + 3 : count - 1;
                if (col > lines[row].len) col = lines[row].len;
            } else if ((mouse_btn == 0 || mouse_btn == 32) && mouse_y >= 2 && mouse_y < rows) {
                size_t nr = top + (size_t)(mouse_y - 2);
                int g = gutter_width();
                size_t tv = left + (size_t)(mouse_x > g ? mouse_x - 1 - g : 0);
                if (nr >= count) nr = count - 1;
                if (mouse_release) {
                    if (sel_active && sel_row == row && sel_col == col) sel_active = 0;
                } else if (mouse_btn == 0) {
                    if (sel_active) full = 1;
                    row = nr; col = col_from_visual(&lines[row], tv);
                    sel_active = 1; sel_row = row; sel_col = col;
                } else if (mouse_btn == 32) {
                    begin_selection(1);
                    row = nr; col = col_from_visual(&lines[row], tv);
                    full = 1;
                }
            }
        } else if ((key >= 1011 && key <= 1016) || (key >= 1021 && key <= 1026)) {
            int mode = key >= 1021 ? 2 : 1;
            int base = key >= 1021 ? key - 10 : key;
            begin_selection(mode);
            if (mode == 2) {
                sel_sticky = 1;
                if (base == 1011 && row) row--;
                else if (base == 1012 && row + 1 < count) row++;
                else if (base == 1013) blk_vcol++;
                else if (base == 1014 && blk_vcol) blk_vcol--;
                else if (base == 1015) blk_vcol = 0;
                else if (base == 1016) blk_vcol = visual_col(&lines[row], lines[row].len);
                col = col_from_visual(&lines[row], blk_vcol);
            } else {
                if (base == 1011 && row) { row--; if (col > lines[row].len) col = lines[row].len; }
                else if (base == 1012 && row + 1 < count) { row++; if (col > lines[row].len) col = lines[row].len; }
                else if (base == 1013) { if (col < l->len) col++; else if (row + 1 < count) { row++; col = 0; } }
                else if (base == 1014) { if (col) col--; else if (row) { row--; col = lines[row].len; } }
                else if (base == 1015) col = 0;
                else if (base == 1016) col = l->len;
            }
            full = 1;
        } else if (key == 1001 || key == 1002 || key == 1003 || key == 1004 ||
                   key == 1005 || key == 1006 || key == 1009 || key == 1010 ||
                   key == 21 || key == 4) {
            if (sel_active && !sel_sticky && !sel_pinned) { sel_active = 0; full = 1; }
            if (sel_active == 2 && !sel_pinned) {
                if (key == 1001 && row) row--;
                else if (key == 1002 && row + 1 < count) row++;
                else if (key == 1003) blk_vcol++;
                else if (key == 1004 && blk_vcol) blk_vcol--;
                else if (key == 1005) blk_vcol = 0;
                else if (key == 1006) blk_vcol = visual_col(&lines[row], lines[row].len);
                else if (key == 1009 || key == 21) {
                    size_t page = (size_t)(rows > 3 ? rows - 3 : 1);
                    row = row > page ? row - page : 0;
                } else if (key == 1010 || key == 4) {
                    size_t page = (size_t)(rows > 3 ? rows - 3 : 1);
                    row = row + page < count ? row + page : count - 1;
                }
                col = col_from_visual(&lines[row], blk_vcol);
                full = 1;
            } else {
                if (key == 1001 && row) { row--; if (col > lines[row].len) col = lines[row].len; }
                else if (key == 1002 && row + 1 < count) { row++; if (col > lines[row].len) col = lines[row].len; }
                else if (key == 1003) { if (col < l->len) col++; else if (row + 1 < count) { row++; col = 0; } }
                else if (key == 1004) { if (col) col--; else if (row) { row--; col = lines[row].len; } }
                else if (key == 1005) col = 0;
                else if (key == 1006) col = l->len;
                else if (key == 1009 || key == 21) {
                    size_t page = (size_t)(rows > 3 ? rows - 3 : 1);
                    row = row > page ? row - page : 0;
                    if (col > lines[row].len) col = lines[row].len;
                } else if (key == 1010 || key == 4) {
                    size_t page = (size_t)(rows > 3 ? rows - 3 : 1);
                    row = row + page < count ? row + page : count - 1;
                    if (col > lines[row].len) col = lines[row].len;
                }
                if (sel_active && sel_sticky) full = 1;
            }
        } else if (key == 13 || key == 10) {
            if (sel_active && !sel_pinned) delete_selection();
            if (split_line()) { modified = 1; full = 1; } else message = "Out of memory";
        } else if (key == 127 || key == 8) {
            if (sel_active && delete_selection()) { full = 1; }
            else if (col) { memmove(l->data + col - 1, l->data + col, l->len - col); l->len--; col--; modified = dirty = 1; }
            else if (row) { size_t pos = lines[row - 1].len; if (join_next(row - 1)) { row--; col = pos; modified = full = 1; } else message = "Out of memory"; }
        } else if (key == 1008) {
            if (sel_active && delete_selection()) { full = 1; }
            else if (col < l->len) { memmove(l->data + col, l->data + col + 1, l->len - col - 1); l->len--; modified = dirty = 1; }
            else if (row + 1 < count) { if (join_next(row)) modified = full = 1; else message = "Out of memory"; }
        } else if (key == 9 || (key >= 32 && key <= 255)) {
            if (sel_active && !sel_pinned && delete_selection()) { l = &lines[row]; full = 1; }
            if (!insert && col < l->len) { l->data[col++] = (char)key; modified = dirty = 1; }
            else if (reserve_line(l, l->len + 1)) { memmove(l->data + col + 1, l->data + col, l->len - col); l->data[col++] = (char)key; l->len++; modified = dirty = 1; }
            else message = "Out of memory";
        }
    }
    printf("\033[?1006l\033[?1002l\033[?1000l\033[r\033[0m\033[?25h\033[2J\033[H"); fflush(stdout);
    if (term_close()) { fprintf(stderr, "qe: cannot restore terminal\n"); return 1; }
    return 0;
}
