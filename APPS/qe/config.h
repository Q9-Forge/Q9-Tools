#ifndef QEDIT_CONFIG_H
#define QEDIT_CONFIG_H

#define CLR_MENU       0
#define CLR_MENU_SEL   1
#define CLR_MENU_BOX   2
#define CLR_STATUS     3
#define CLR_GUTTER     4
#define CLR_GUTTER_CUR 5
#define CLR_SELECTION  6
#define CLR_MATCH      7
#define CLR_SYN_KW     8
#define CLR_SYN_TYPE   9
#define CLR_SYN_STR    10
#define CLR_SYN_NUM    11
#define CLR_SYN_COM    12
#define CLR_SYN_PRE    13
#define CLR_COUNT      14

#define THEME_COUNT 5

#define MACRO_MAX      24
#define MACRO_NAME_MAX 32
#define MACRO_BODY_MAX 1024

/* Scope values match syntax_mode: 0 = Global (All), 1 = C, 2 = 68k ASM, 3 = Markdown */
#define MACRO_SCOPE_ALL 0
#define MACRO_SCOPE_C   1
#define MACRO_SCOPE_ASM 2
#define MACRO_SCOPE_MD  3
#define MACRO_SCOPE_COUNT 4

typedef struct {
    int fg;   /* -1 = default, 0..255 = 256-color index */
    int bg;   /* -1 = default, 0..255 = 256-color index */
    int bold; /* 0 or 1 */
} ColorSlot;

typedef struct {
    int scope;
    char name[MACRO_NAME_MAX];
    char body[MACRO_BODY_MAX];
} MacroDef;

void config_apply_theme(int idx);
int config_theme_index(void);
const char *config_theme_name(int idx);
const char *config_color_name(int slot, int de);
const char *config_color_key(int slot);
const char *config_ansi(int slot);
void config_get_slot(int slot, ColorSlot *out);
void config_set_slot(int slot, int fg, int bg, int bold);

void config_init_macros(void);
int config_macro_count(void);
int config_macro_get(int idx, MacroDef *out);
int config_macro_set(int idx, int scope, const char *name, const char *body);
int config_macro_add(int scope, const char *name, const char *body);
int config_macro_delete(int idx);
const char *config_scope_name(int scope, int de);
const char *config_scope_key(int scope);

int config_wrap_width(int scope);
void config_set_wrap_width(int scope, int width);

int config_load(int *show_numbers, int *lang_de);
int config_save(int show_numbers, int lang_de);
const char *config_path(void);

#endif
