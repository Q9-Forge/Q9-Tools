#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ANSI_STRIDE 32

static ColorSlot cfg_slots[CLR_COUNT];
static char cfg_ansi[CLR_COUNT * ANSI_STRIDE];
static int cfg_theme;
#if !defined(Q9_OS9) && !(defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME)
static char cfg_path_buf[256];
#endif
static MacroDef cfg_macros[MACRO_MAX];
static int cfg_macro_cnt;
static char cfg_line_buf[1280];
static int cfg_wrap[MACRO_SCOPE_COUNT] = { 0, 100, 80, 128 };

int config_wrap_width(int scope)
{
    if (scope < 0 || scope >= MACRO_SCOPE_COUNT) return 0;
    return cfg_wrap[scope];
}

void config_set_wrap_width(int scope, int width)
{
    if (scope < 0 || scope >= MACRO_SCOPE_COUNT) return;
    if (width < 0) width = 0;
    if (width > 500) width = 500;
    cfg_wrap[scope] = width;
}

static const char *wrap_key(int scope)
{
    switch (scope) {
    case MACRO_SCOPE_C:   return "c";
    case MACRO_SCOPE_ASM: return "asm";
    case MACRO_SCOPE_MD:  return "md";
    default:              return "off";
    }
}

static void copy_str(char *dst, size_t cap, const char *src)
{
    size_t i = 0;
    if (!cap) return;
    if (src) {
        while (src[i] && i + 1 < cap) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = 0;
}

const char *config_scope_name(int scope, int de)
{
    switch (scope) {
    case MACRO_SCOPE_C:   return "C";
    case MACRO_SCOPE_ASM: return "68k ASM";
    case MACRO_SCOPE_MD:  return "Markdown";
    default:              return de ? "Global" : "Global";
    }
}

const char *config_scope_key(int scope)
{
    switch (scope) {
    case MACRO_SCOPE_C:   return "c";
    case MACRO_SCOPE_ASM: return "asm";
    case MACRO_SCOPE_MD:  return "md";
    default:              return "all";
    }
}

static int parse_scope_key(const char *s)
{
    if (strcmp(s, "c") == 0 || strcmp(s, "C") == 0) return MACRO_SCOPE_C;
    if (strcmp(s, "asm") == 0 || strcmp(s, "ASM") == 0) return MACRO_SCOPE_ASM;
    if (strcmp(s, "md") == 0 || strcmp(s, "MD") == 0) return MACRO_SCOPE_MD;
    return MACRO_SCOPE_ALL;
}

int config_macro_count(void)
{
    return cfg_macro_cnt;
}

int config_macro_get(int idx, MacroDef *out)
{
    if (!out || idx < 0 || idx >= cfg_macro_cnt) return 0;
    out->scope = cfg_macros[idx].scope;
    copy_str(out->name, MACRO_NAME_MAX, cfg_macros[idx].name);
    copy_str(out->body, MACRO_BODY_MAX, cfg_macros[idx].body);
    return 1;
}

int config_macro_set(int idx, int scope, const char *name, const char *body)
{
    if (idx < 0 || idx >= cfg_macro_cnt) return 0;
    if (scope < 0 || scope >= MACRO_SCOPE_COUNT) scope = MACRO_SCOPE_ALL;
    cfg_macros[idx].scope = scope;
    copy_str(cfg_macros[idx].name, MACRO_NAME_MAX, name);
    copy_str(cfg_macros[idx].body, MACRO_BODY_MAX, body);
    return 1;
}

int config_macro_add(int scope, const char *name, const char *body)
{
    int idx;
    if (cfg_macro_cnt >= MACRO_MAX) return -1;
    idx = cfg_macro_cnt++;
    config_macro_set(idx, scope, name, body);
    return idx;
}

int config_macro_delete(int idx)
{
    int i;
    if (idx < 0 || idx >= cfg_macro_cnt) return 0;
    for (i = idx; i + 1 < cfg_macro_cnt; i++) {
        cfg_macros[i].scope = cfg_macros[i + 1].scope;
        copy_str(cfg_macros[i].name, MACRO_NAME_MAX, cfg_macros[i + 1].name);
        copy_str(cfg_macros[i].body, MACRO_BODY_MAX, cfg_macros[i + 1].body);
    }
    cfg_macro_cnt--;
    return 1;
}

void config_init_macros(void)
{
    cfg_macro_cnt = 0;
    config_macro_add(MACRO_SCOPE_C, "File Header",
        "@{TOP}/*\\n * File: ${FILE}\\n * Date: ${DATE}\\n * Author: ${USER}\\n * Description: ${CURSOR}\\n */\\n\\n");
    config_macro_add(MACRO_SCOPE_C, "Function Header",
        "/*\\n * Function: ${CURSOR}\\n * Params:   \\n * Returns:  \\n */\\n");
    config_macro_add(MACRO_SCOPE_C, "Block Header",
        "/* ==========================================================================\\n * ${CURSOR}\\n * ========================================================================== */\\n");
    config_macro_add(MACRO_SCOPE_ALL, "Date Stamp",
        "${DATE}");
    config_macro_add(MACRO_SCOPE_ALL, "Comment Lines",
        "@{COMMENT}");
    config_macro_add(MACRO_SCOPE_ALL, "Uncomment Lines",
        "@{UNCOMMENT}");
}

static void rebuild_ansi(int slot)
{
    char *dst = cfg_ansi + slot * ANSI_STRIDE;
    ColorSlot *s = &cfg_slots[slot];
    int pos = 0;
    if (!s->bold && s->fg < 0 && s->bg < 0) {
        dst[0] = 0;
        return;
    }
    dst[pos++] = '\033';
    dst[pos++] = '[';
    if (s->bold) {
        dst[pos++] = '1';
    }
    if (s->fg >= 0) {
        if (pos > 2) dst[pos++] = ';';
        pos += sprintf(dst + pos, "38;5;%d", s->fg);
    }
    if (s->bg >= 0) {
        if (pos > 2) dst[pos++] = ';';
        pos += sprintf(dst + pos, "48;5;%d", s->bg);
    }
    dst[pos++] = 'm';
    dst[pos] = 0;
}

void config_set_slot(int slot, int fg, int bg, int bold)
{
    if (slot < 0 || slot >= CLR_COUNT) return;
    cfg_slots[slot].fg = fg;
    cfg_slots[slot].bg = bg;
    cfg_slots[slot].bold = bold ? 1 : 0;
    rebuild_ansi(slot);
}

void config_get_slot(int slot, ColorSlot *out)
{
    if (slot < 0 || slot >= CLR_COUNT) {
        out->fg = -1; out->bg = -1; out->bold = 0;
        return;
    }
    out->fg = cfg_slots[slot].fg;
    out->bg = cfg_slots[slot].bg;
    out->bold = cfg_slots[slot].bold;
}

const char *config_ansi(int slot)
{
    if (slot < 0 || slot >= CLR_COUNT) return "";
    return cfg_ansi + slot * ANSI_STRIDE;
}

int config_theme_index(void)
{
    return cfg_theme;
}

const char *config_theme_name(int idx)
{
    switch (idx) {
    case 1: return "Green";
    case 2: return "Amber";
    case 3: return "Coffee";
    case 4: return "Air";
    default: return "Ocean";
    }
}

const char *config_color_key(int slot)
{
    switch (slot) {
    case CLR_MENU:       return "menu";
    case CLR_MENU_SEL:   return "menu_sel";
    case CLR_MENU_BOX:   return "menu_box";
    case CLR_STATUS:     return "status";
    case CLR_GUTTER:     return "gutter";
    case CLR_GUTTER_CUR: return "gutter_cur";
    case CLR_SELECTION:  return "selection";
    case CLR_MATCH:      return "match";
    case CLR_SYN_KW:     return "keyword";
    case CLR_SYN_TYPE:   return "type";
    case CLR_SYN_STR:    return "string";
    case CLR_SYN_NUM:    return "number";
    case CLR_SYN_COM:    return "comment";
    case CLR_SYN_PRE:    return "preproc";
    default:             return "text";
    }
}

const char *config_color_name(int slot, int de)
{
    if (de) {
        switch (slot) {
        case CLR_MENU:       return "Men\xc3\xbc" "leiste";
        case CLR_MENU_SEL:   return "Men\xc3\xbc" " aktiv";
        case CLR_MENU_BOX:   return "Men\xc3\xbc" "-Fenster";
        case CLR_STATUS:     return "Statuszeile";
        case CLR_GUTTER:     return "Randspalte";
        case CLR_GUTTER_CUR: return "Rand aktiv";
        case CLR_SELECTION:  return "Auswahl";
        case CLR_MATCH:      return "Suchtreffer";
        case CLR_SYN_KW:     return "Schl\xc3\xbc" "sselwort";
        case CLR_SYN_TYPE:   return "Typ / Register";
        case CLR_SYN_STR:    return "Text / String";
        case CLR_SYN_NUM:    return "Zahlen";
        case CLR_SYN_COM:    return "Kommentar";
        case CLR_SYN_PRE:    return "Direktive";
        default:             return "Text";
        }
    }
    switch (slot) {
    case CLR_MENU:       return "Menu Bar";
    case CLR_MENU_SEL:   return "Menu Active";
    case CLR_MENU_BOX:   return "Menu Box";
    case CLR_STATUS:     return "Status Bar";
    case CLR_GUTTER:     return "Gutter";
    case CLR_GUTTER_CUR: return "Gutter Active";
    case CLR_SELECTION:  return "Selection";
    case CLR_MATCH:      return "Search Match";
    case CLR_SYN_KW:     return "Keyword";
    case CLR_SYN_TYPE:   return "Type / Reg";
    case CLR_SYN_STR:    return "String";
    case CLR_SYN_NUM:    return "Number";
    case CLR_SYN_COM:    return "Comment";
    case CLR_SYN_PRE:    return "Directive";
    default:             return "Text";
    }
}

void config_apply_theme(int idx)
{
    cfg_theme = ((idx % THEME_COUNT) + THEME_COUNT) % THEME_COUNT;
    if (cfg_theme == 1) { /* Green: classic phosphor green high-contrast */
        config_set_slot(CLR_MENU,       231,  28, 1);
        config_set_slot(CLR_MENU_SEL,    16,  82, 1);
        config_set_slot(CLR_MENU_BOX,   156,  22, 0);
        config_set_slot(CLR_STATUS,     231,  28, 1);
        config_set_slot(CLR_GUTTER,      40, 234, 0);
        config_set_slot(CLR_GUTTER_CUR, 231,  28, 1);
        config_set_slot(CLR_SELECTION,   16,  82, 0);
        config_set_slot(CLR_MATCH,      231,  -1, 1);
        config_set_slot(CLR_SYN_KW,      82,  -1, 1);
        config_set_slot(CLR_SYN_TYPE,    48,  -1, 0);
        config_set_slot(CLR_SYN_STR,    190,  -1, 0);
        config_set_slot(CLR_SYN_NUM,    157,  -1, 0);
        config_set_slot(CLR_SYN_COM,     65,  -1, 0);
        config_set_slot(CLR_SYN_PRE,    118,  -1, 1);
    } else if (cfg_theme == 2) { /* Amber: warm retro amber high-contrast */
        config_set_slot(CLR_MENU,        16, 172, 1);
        config_set_slot(CLR_MENU_SEL,    16, 220, 1);
        config_set_slot(CLR_MENU_BOX,   223,  58, 0);
        config_set_slot(CLR_STATUS,      16, 172, 1);
        config_set_slot(CLR_GUTTER,     214, 234, 0);
        config_set_slot(CLR_GUTTER_CUR,  16, 172, 1);
        config_set_slot(CLR_SELECTION,   16, 220, 0);
        config_set_slot(CLR_MATCH,      231,  -1, 1);
        config_set_slot(CLR_SYN_KW,     214,  -1, 1);
        config_set_slot(CLR_SYN_TYPE,   208,  -1, 0);
        config_set_slot(CLR_SYN_STR,    229,  -1, 0);
        config_set_slot(CLR_SYN_NUM,    203,  -1, 0);
        config_set_slot(CLR_SYN_COM,    137,  -1, 0);
        config_set_slot(CLR_SYN_PRE,    220,  -1, 1);
    } else if (cfg_theme == 3) { /* Coffee: espresso brown + caramel + cream */
        config_set_slot(CLR_MENU,       230,  94, 1);
        config_set_slot(CLR_MENU_SEL,    16, 180, 1);
        config_set_slot(CLR_MENU_BOX,   223,  52, 0);
        config_set_slot(CLR_STATUS,     230,  94, 1);
        config_set_slot(CLR_GUTTER,     180, 235, 0);
        config_set_slot(CLR_GUTTER_CUR, 230, 130, 1);
        config_set_slot(CLR_SELECTION,   16, 180, 0);
        config_set_slot(CLR_MATCH,      222,  -1, 1);
        config_set_slot(CLR_SYN_KW,     215,  -1, 1);
        config_set_slot(CLR_SYN_TYPE,   180,  -1, 0);
        config_set_slot(CLR_SYN_STR,    223,  -1, 0);
        config_set_slot(CLR_SYN_NUM,    209,  -1, 0);
        config_set_slot(CLR_SYN_COM,    101,  -1, 0);
        config_set_slot(CLR_SYN_PRE,    173,  -1, 1);
    } else if (cfg_theme == 4) { /* Air: crisp silver/white + deep sky blue */
        config_set_slot(CLR_MENU,        17, 254, 1);
        config_set_slot(CLR_MENU_SEL,   231,  33, 1);
        config_set_slot(CLR_MENU_BOX,    16, 255, 0);
        config_set_slot(CLR_STATUS,      17, 254, 1);
        config_set_slot(CLR_GUTTER,     236, 252, 0);
        config_set_slot(CLR_GUTTER_CUR, 231,  33, 1);
        config_set_slot(CLR_SELECTION,   16, 153, 0);
        config_set_slot(CLR_MATCH,      196,  -1, 1);
        config_set_slot(CLR_SYN_KW,      39,  -1, 1);
        config_set_slot(CLR_SYN_TYPE,    45,  -1, 0);
        config_set_slot(CLR_SYN_STR,    214,  -1, 0);
        config_set_slot(CLR_SYN_NUM,    177,  -1, 0);
        config_set_slot(CLR_SYN_COM,     71,  -1, 0);
        config_set_slot(CLR_SYN_PRE,     75,  -1, 1);
    } else { /* Ocean: deep ocean blue + bright cyan */
        config_set_slot(CLR_MENU,       231,  24, 1);
        config_set_slot(CLR_MENU_SEL,    16,  45, 1);
        config_set_slot(CLR_MENU_BOX,   195,  17, 0);
        config_set_slot(CLR_STATUS,     231,  24, 1);
        config_set_slot(CLR_GUTTER,     117, 235, 0);
        config_set_slot(CLR_GUTTER_CUR, 231,  31, 1);
        config_set_slot(CLR_SELECTION,   16,  39, 0);
        config_set_slot(CLR_MATCH,      226,  -1, 1);
        config_set_slot(CLR_SYN_KW,      87,  -1, 1);
        config_set_slot(CLR_SYN_TYPE,   117,  -1, 0);
        config_set_slot(CLR_SYN_STR,    221,  -1, 0);
        config_set_slot(CLR_SYN_NUM,    213,  -1, 0);
        config_set_slot(CLR_SYN_COM,    114,  -1, 0);
        config_set_slot(CLR_SYN_PRE,     75,  -1, 1);
    }
}

const char *config_path(void)
{
    const char *env = getenv("QECONF");
    if (env && *env) return env;
#if defined(Q9_OS9) || (defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME)
    return "/dd/SYS/qe.conf";
#else
    {
        const char *home = getenv("HOME");
        if (home && *home && strlen(home) + 12 < sizeof(cfg_path_buf)) {
            sprintf(cfg_path_buf, "%s/.qe.conf", home);
            return cfg_path_buf;
        }
        return "qe.conf";
    }
#endif
}

static int parse_int(const char **pp, int *out)
{
    const char *p = *pp;
    int sign = 1, v = 0, digits = 0;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '-') { sign = -1; p++; }
    while (*p >= '0' && *p <= '9') { v = v * 10 + (*p++ - '0'); digits++; }
    if (!digits) return 0;
    *out = sign * v;
    *pp = p;
    return 1;
}

int config_load(int *show_numbers, int *lang_de)
{
    FILE *f = fopen(config_path(), "rb");
    int i, saw_macro = 0;
    if (!f) return 0;
    while (fgets(cfg_line_buf, (int)sizeof(cfg_line_buf), f)) {
        char *eq = strchr(cfg_line_buf, '=');
        char *end;
        if (!eq || cfg_line_buf[0] == '#' || cfg_line_buf[0] == ';') continue;
        *eq = 0;
        end = eq + 1;
        while (*end && *end != '\r' && *end != '\n') end++;
        *end = 0;
        if (strcmp(cfg_line_buf, "theme") == 0) {
            for (i = 0; i < THEME_COUNT; i++) {
                if (strcmp(eq + 1, config_theme_name(i)) == 0) {
                    config_apply_theme(i);
                    break;
                }
            }
        } else if (strcmp(cfg_line_buf, "numbers") == 0 && show_numbers) {
            *show_numbers = (eq[1] == '1') ? 1 : 0;
        } else if (strcmp(cfg_line_buf, "language") == 0 && lang_de) {
            if (eq[1] == 'D' || eq[1] == 'd') *lang_de = 1;
            else if (eq[1] == 'E' || eq[1] == 'e') *lang_de = 0;
        } else if (strcmp(cfg_line_buf, "macro") == 0) {
            char *p1 = strchr(eq + 1, '|');
            char *p2 = p1 ? strchr(p1 + 1, '|') : 0;
            if (p1 && p2) {
                *p1 = 0;
                *p2 = 0;
                if (!saw_macro) { cfg_macro_cnt = 0; saw_macro = 1; }
                config_macro_add(parse_scope_key(eq + 1), p1 + 1, p2 + 1);
            }
        } else if (strncmp(cfg_line_buf, "wrap.", 5) == 0) {
            for (i = 0; i < MACRO_SCOPE_COUNT; i++) {
                if (strcmp(cfg_line_buf + 5, wrap_key(i)) == 0) {
                    const char *p = eq + 1;
                    int w = 0;
                    if (parse_int(&p, &w)) config_set_wrap_width(i, w);
                    break;
                }
            }
        } else if (strncmp(cfg_line_buf, "color.", 6) == 0) {
            for (i = 0; i < CLR_COUNT; i++) {
                if (strcmp(cfg_line_buf + 6, config_color_key(i)) == 0) {
                    const char *p = eq + 1;
                    int fg = -1, bg = -1, bold = 0;
                    if (parse_int(&p, &fg)) {
                        if (*p == ',') { p++; parse_int(&p, &bg); }
                        if (*p == ',') { p++; parse_int(&p, &bold); }
                        if (fg >= -1 && fg <= 255 && bg >= -1 && bg <= 255) {
                            config_set_slot(i, fg, bg, bold);
                        }
                    }
                    break;
                }
            }
        }
    }
    fclose(f);
    return 1;
}

int config_save(int show_numbers, int lang_de)
{
    FILE *f = fopen(config_path(), "wb");
    int i;
    if (!f) return 0;
#if defined(Q9_OS9) || (defined(Q9_TOOL_RUNTIME) && Q9_TOOL_RUNTIME)
    fprintf(f, "# qe configuration\r");
    fprintf(f, "theme=%s\r", config_theme_name(cfg_theme));
    fprintf(f, "numbers=%d\r", show_numbers ? 1 : 0);
    fprintf(f, "language=%s\r", lang_de ? "DE" : "EN");
    for (i = 0; i < CLR_COUNT; i++) {
        fprintf(f, "color.%s=%d,%d,%d\r",
                config_color_key(i), cfg_slots[i].fg, cfg_slots[i].bg, cfg_slots[i].bold);
    }
    for (i = 0; i < MACRO_SCOPE_COUNT; i++) {
        fprintf(f, "wrap.%s=%d\r", wrap_key(i), cfg_wrap[i]);
    }
    for (i = 0; i < cfg_macro_cnt; i++) {
        fprintf(f, "macro=%s|%s|%s\r",
                config_scope_key(cfg_macros[i].scope), cfg_macros[i].name, cfg_macros[i].body);
    }
#else
    fprintf(f, "# qe configuration\n");
    fprintf(f, "theme=%s\n", config_theme_name(cfg_theme));
    fprintf(f, "numbers=%d\n", show_numbers ? 1 : 0);
    fprintf(f, "language=%s\n", lang_de ? "DE" : "EN");
    for (i = 0; i < CLR_COUNT; i++) {
        fprintf(f, "color.%s=%d,%d,%d\n",
                config_color_key(i), cfg_slots[i].fg, cfg_slots[i].bg, cfg_slots[i].bold);
    }
    for (i = 0; i < MACRO_SCOPE_COUNT; i++) {
        fprintf(f, "wrap.%s=%d\n", wrap_key(i), cfg_wrap[i]);
    }
    for (i = 0; i < cfg_macro_cnt; i++) {
        fprintf(f, "macro=%s|%s|%s\n",
                config_scope_key(cfg_macros[i].scope), cfg_macros[i].name, cfg_macros[i].body);
    }
#endif
    return fclose(f) == 0;
}
