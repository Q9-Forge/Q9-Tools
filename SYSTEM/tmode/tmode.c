/* Native Q9 tmode: inspect/update an inherited SCF path through IOMan.
 * The older Q9-OS 68k utility remains unchanged. This port uses native options. */
#include <stdio.h>
#include "../../include/q9_error.h"
#include <stdlib.h>
#include <string.h>
#include <scf.h>
#include <sg_codes.h>
struct field { const char *name; size_t offset; int flag; };
#define FIELD(n, member, f) return (struct field){n, offsetof(scf_path_opts, member), f}
static struct field field(unsigned int i)
{
    switch (i) {
    case 0: FIELD("upc", pd_case, 1);
    case 1: FIELD("bsb", pd_backsp, 1);
    case 2: FIELD("bsl", pd_delete, 1);
    case 3: FIELD("echo", pd_echo, 1);
    case 4: FIELD("lf", pd_alf, 1);
    case 5: FIELD("null", pd_nulls, 0);
    case 6: FIELD("page", pd_page, 0);
    case 7: FIELD("bell", pd_bellch, 0);
    case 8: FIELD("bse", pd_bspch, 0);
    case 9: FIELD("eof", pd_eofch, 0);
    case 10: FIELD("eor", pd_eorch, -1);
    case 11: FIELD("intr", pd_intr, 0);
    case 12: FIELD("quit", pd_quit, 0);
    default: FIELD("pause", pd_pause, 1);
    }
}
static int lower(int c) { return c >= 'A' && c <= 'Z' ? c+'a'-'A' : c; }
static int same(const char *a, size_t n, const char *b)
{
    size_t i;
    for (i = 0; i < n; i++) if (!b[i] || lower((unsigned char)a[i]) != lower((unsigned char)b[i])) return 0;
    return !b[n];
}
static int value(const char *s)
{
    if (s[0] == '^' && s[1] && !s[2]) {
        int c = s[1]; if (c == '?') return 127;
        if (c >= 'a' && c <= 'z') c -= 'a'-'A';
        return c >= '@' && c <= '_' ? c & 31 : -1;
    }
    if (same(s,strlen(s),"nul")) return 0;
    if (same(s,strlen(s),"eot")) return 4;
    if (same(s,strlen(s),"bel")) return 7;
    if (same(s,strlen(s),"bs")) return 8;
    if (same(s,strlen(s),"ht")) return 9;
    if (same(s,strlen(s),"lf")) return 10;
    if (same(s,strlen(s),"cr")) return 13;
    if (same(s,strlen(s),"esc")) return 27;
    if (same(s,strlen(s),"del")) return 127;
    if (*s < '0' || *s > '9') return -1;
    char *end;
    unsigned long n = strtoul(s, &end, s[0] == '0' && (s[1] == 'x' || s[1] == 'X') ? 16 : 10);
    return end == s || *end || n > 255 ? -1 : (int)n;
}
static void usage(void)
{
    fputs("Usage: tmode [-w=path] [option ...]\015", stdout);
    fputs("Flags: upc bsb bsl echo lf (prefix no to disable)\015", stdout);
    fputs("Values: null page bell bse eof intr quit; eor is read-only\015", stdout);
    fputs("Values accept decimal, 0x hex, ^character, or ASCII mnemonic.\015", stdout);
    fputs("Mappings: delchrl=^H deline=^U endofile=^D; no mapped strings.\015", stdout);
    fputs("Paging and other unimplemented settings are rejected.\015", stdout);
}
static int apply(scf_path_opts *p, const char *arg)
{
    size_t n = 0; while (arg[n] && arg[n] != '=') n++;
    if (arg[n] == '=' && (same(arg,n,"delchrl") || same(arg,n,"deline") || same(arg,n,"endofile"))) {
        int c = value(arg+n+1);
        if (c < 0 || (c > 31 && c != 127)) return 1;
        unsigned int code = same(arg,n,"delchrl") ? Q9A_EDIT_DELCHRL : same(arg,n,"deline") ? Q9A_EDIT_DELINE : Q9A_EDIT_ENDOFILE;
        if (code == Q9A_EDIT_ENDOFILE) {
            for (unsigned int j = 0; j < 32; j++) if (p->pd_inmap[j].type == Q9A_MAP_EDIT && p->pd_inmap[j].func_code == code)
                p->pd_inmap[j] = (struct q9a_inmap){0};
            p->pd_eofch = (uint8_t)c;
        }
        if (!c) return code == Q9A_EDIT_ENDOFILE ? 0 : 1;
        unsigned int index = c == 127 ? 31 : (unsigned int)c-1;
        if (p->pd_inmap[index].type == Q9A_MAP_EDIT && p->pd_inmap[index].func_code == Q9A_EDIT_ENDOREC) return 1;
        p->pd_inmap[index] = (struct q9a_inmap){Q9A_MAP_EDIT, (uint16_t)code, 0, 0}; return 0;
    }
    for (unsigned int i = 0; i < 14; i++) {
        struct field f = field(i);
        int on = 1, match = same(arg,n,f.name);
        if (!match && n > 2 && lower(arg[0]) == 'n' && lower(arg[1]) == 'o' && f.flag == 1) {
            match = same(arg+2,n-2,f.name); on = 0;
        }
        if (!match && i == 6) match = same(arg,n,"pag");
        if (!match) continue;
        if (f.flag < 0) return 1;
        int v;
        if (f.flag) { if (arg[n]) return 1; v = on ? 255 : 0; }
        else { if (arg[n] != '=') return 1; v = value(arg+n+1); if (v < 0) return 1; }
        if (i == 9) {
            /* EOF is a mapped function in portable SCF, not an independent key. */
            if (v > 31) return 1;
            for (unsigned int j = 0; j < 32; j++) if (p->pd_inmap[j].type == Q9A_MAP_EDIT && p->pd_inmap[j].func_code == Q9A_EDIT_ENDOFILE)
                p->pd_inmap[j] = (struct q9a_inmap){0};
            if (v) {
                unsigned int j = (unsigned int)v-1;
                if (p->pd_inmap[j].type == Q9A_MAP_EDIT && p->pd_inmap[j].func_code == Q9A_EDIT_ENDOREC) return 1;
                p->pd_inmap[j] = (struct q9a_inmap){Q9A_MAP_EDIT, Q9A_EDIT_ENDOFILE, 0, 0};
            }
        }
        ((unsigned char *)p)[f.offset] = (unsigned char)v; return 0;
    }
    return 1;
}
int main(int argc, char **argv)
{
    unsigned int path = 0;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a,"-?")) { usage(); return 0; }
        if (a[0] == '-' && lower(a[1]) == 'w' && a[2] == '=') {
            int n = value(a+3);
            if (n < 0 || n > 31) { fputs("tmode: invalid path\015",stderr); return 1; }
            path = (unsigned int)n;
        } else if (a[0] == '-') { fprintf(stderr,"tmode: unsupported option '%s'\015",a); return 1; }
    }
    scf_path_opts options;
    error_code error = _os_gs_popt(path, &options);
    if (error) { fprintf(stderr,"tmode: cannot read path %u options (error " Q9_ERROR_FORMAT ")\015",path,Q9_ERROR_ARGS(error)); return 1; }
    int changed = 0;
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '-') continue;
        if (apply(&options,argv[i])) { fprintf(stderr,"tmode: invalid or unsupported parameter '%s'\015",argv[i]); return 1; }
        changed = 1;
    }
    if (changed) {
        error = _os_ss_popt(path, &options);
        if (error) { fprintf(stderr,"tmode: options unchanged (error " Q9_ERROR_FORMAT ")\015",Q9_ERROR_ARGS(error)); return 1; }
    } else {
        for (unsigned int i = 0; i < 14; i++) {
            struct field f = field(i); unsigned int n = ((unsigned char *)&options)[f.offset];
            if (i) putchar(' ');
            if (f.flag == 1) printf("%s%s", n ? "" : "no", f.name);
            else printf("%s=0x%02X",f.name,n);
        }
        putchar('\015');
        for (unsigned int i = 0; i < 32; i++) {
            const struct q9a_inmap *m = &options.pd_inmap[i];
            if (m->type != Q9A_MAP_EDIT) continue;
            const char *name = m->func_code == Q9A_EDIT_DELCHRL ? "DELCHRL" : m->func_code == Q9A_EDIT_DELINE ? "DELINE" :
                m->func_code == Q9A_EDIT_ENDOREC ? "ENDOREC" : "ENDOFILE";
            printf("0x%02X=%s ",i == 31 ? 127 : i+1,name);
        }
        putchar('\015');
    }
    return 0;
}
