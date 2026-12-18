//-------------------------------------------------------------------------------------------------
// File:        man.c
//
// Description: Display manual pages (UNIX man). Pages are plain text files <name>.<section>
//              (or <name>, <name>.txt) in the directories of -M, MANPATH or /dd/SYS/MAN. Without
//              a page the command's own usage text ("<name> -?") is shown. -k and -f search the
//              NAME lines of all pages (apropos, whatis); -w prints the path only.
// Owner:       afoe / ada
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-08| 0.10| Initial version                                                          | ada
// 26-12-13| 0.11| Q9G globals and a character table of page suffixes for x86 and ESP32    | afoe
//---------+-----+--------------------------------------------------------------------------+------

#include "../../include/q9_tool_abi.h"
#include <ctype.h>
#include <dir.h>
#include <UNIX/stat.h>
#if Q9_TOOL_RUNTIME
#include <modes.h>
#endif
#include "../common/unix.h"
#include "../common/mdrender.h"
#include "../common/pager.h"

#define MAX_DIRS        32      // manual directories (including language subdirs)
#define NAME_SCAN_LINES 12      // lines read to find the NAME line of a page

extern int system(const char *command);

#define Q9_TOOL_STORAGE_SIZE 2048   // globals of this tool (module data: + 256)
#include "../../include/q9_globals.h"

struct q9_globals {
    int dir_count;
    const char *dirs[MAX_DIRS];
    char path_copy[512];     // copy of the base directory list, split in place
    char dir_pool[1024];     // storage for expanded <dir>/<LANG> paths
    size_t pool_used;
};
Q9_GLOBALS_DEFINE;

// Suffixes of a page without a given section, in search order. A switch instead of a pointer
// table or 2D array: works on QCC/68k and needs no absolute addresses on x86/ESP32.
#define PAGE_SUFFIXES   11
static const char *page_suffix(int index)
{
    switch (index) {
    case 0:  return ".1";
    case 1:  return ".2";
    case 2:  return ".3";
    case 3:  return ".4";
    case 4:  return ".5";
    case 5:  return ".6";
    case 6:  return ".7";
    case 7:  return ".8";
    case 8:  return ".9";
    case 9:  return "";
    case 10: return ".txt";
    default: return "";
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    man [-p] [-r] [-L lang] [-M path] [-w] [section] name ..." U_NL, stdout);
    fputs("          man -k keyword ...    (apropos)" U_NL, stdout);
    fputs("          man -f name ...       (whatis)" U_NL, stdout);
    fputs("Purpose:  display manual pages (rendered via md)" U_NL, stdout);
    fputs("     -f       show the one-line description of each name" U_NL, stdout);
    fputs("     -k       search the one-line descriptions for the keywords" U_NL, stdout);
    fputs("     -L lang  language directory (default: LANGUAGE, fallback LANGDEFAULT or EN)" U_NL, stdout);
    fputs("     -M path  manual directories, separated by ':' (default: MANPATH" U_NL, stdout);
    fputs("              or /dd/SYS/MAN)" U_NL, stdout);
    fputs("     -p       disable built-in pager (print directly)" U_NL, stdout);
    fputs("     -r       raw text without ANSI Markdown rendering" U_NL, stdout);
    fputs("     -w       print the location of the page instead of displaying it" U_NL, stdout);
    fputs("A page is a text file name.section, name or name.txt. Without a page the" U_NL,
          stdout);
    fputs("usage text of the command (name -?) is shown." U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    set_dirs
// Description: Split a directory list separated by ':' or ' '.
// Parameter:   const char *value                       list
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void norm_lang(const char *raw, char out[16])
{
    int i = 0;

    out[0] = 0;
    if (raw == NULL) return;
    while (*raw && *raw != '_' && *raw != '.' && *raw != ':' && i < 15) {
        if (isalpha((unsigned char)*raw) || isdigit((unsigned char)*raw) || *raw == '-') {
            out[i++] = (char)toupper((unsigned char)*raw);
        }
        ++raw;
    }
    out[i] = 0;
}

static void add_dir(const char *base, const char *sub)
{
    size_t blen;
    size_t slen;
    size_t need;
    char *dst;

    if (Q9G.dir_count >= MAX_DIRS || base == NULL || *base == 0) return;
    if (sub == NULL || *sub == 0) {
        Q9G.dirs[Q9G.dir_count++] = base;
        return;
    }
    blen = strlen(base);
    slen = strlen(sub);
    need = blen + 1 + slen + 1;
    if (Q9G.pool_used + need > sizeof Q9G.dir_pool) return;
    dst = Q9G.dir_pool + Q9G.pool_used;
    memcpy(dst, base, blen);
    if (blen > 0 && base[blen - 1] == '/') {
        memcpy(dst + blen, sub, slen + 1);
        Q9G.pool_used += blen + slen + 1;
    } else {
        dst[blen] = '/';
        memcpy(dst + blen + 1, sub, slen + 1);
        Q9G.pool_used += need;
    }
    Q9G.dirs[Q9G.dir_count++] = dst;
}

static void set_dirs(const char *value, const char *lang, const char *fallback)
{
    char *item;

    Q9G.dir_count = 0;
    Q9G.pool_used = 0;
    strncpy(Q9G.path_copy, value, sizeof Q9G.path_copy - 1);
    Q9G.path_copy[sizeof Q9G.path_copy - 1] = 0;
    for (item = strtok(Q9G.path_copy, ": "); item != NULL && Q9G.dir_count < MAX_DIRS;
         item = strtok(NULL, ": ")) {
        if (lang != NULL && *lang != 0) add_dir(item, lang);
        if (fallback != NULL && *fallback != 0 &&
            (lang == NULL || strcmp(lang, fallback) != 0)) {
            add_dir(item, fallback);
        }
        add_dir(item, NULL);
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    find_page
// Description: Find the page of a name: name.section if a section is given, otherwise the
//              first of name.1 ... name.9, name, name.txt in each directory.
// Parameter:   const char *name                        command name
//              const char *section                     section or NULL
//              char *path                              receives the path (U_PATH_MAX)
// Return:      int                                     1 if found
//-------------------------------------------------------------------------------------------------
static int find_page(const char *name, const char *section, char *path)
{
    struct stat info;
    char file[U_PATH_MAX];
    int index;
    int suffix;

    for (index = 0; index < Q9G.dir_count; ++index) {
        for (suffix = 0; suffix < PAGE_SUFFIXES; ++suffix) {
            if (section != NULL) {
                if (suffix > 0) break;
                if (strlen(name) + strlen(section) + 2 >= sizeof file) return 0;
                sprintf(file, "%s.%s", name, section);
            } else {
                if (strlen(name) + 5 >= sizeof file) return 0;
                sprintf(file, "%s%s", name, page_suffix(suffix));
            }
            if (u_join(path, Q9G.dirs[index], file) && stat(path, &info) == 0 && !(info.st_mode & S_IFDIR))
                return 1;
        }
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    show_file
// Description: Copy a page to standard output; LF and CR LF line ends become CR.
// Parameter:   const char *path                        page file
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static const char *section_title(char sec, int is_de)
{
    if (is_de) {
        switch (sec) {
        case '1': return "Systemkommandos (Kapitel 1)";
        case '2': return "Systemaufrufe (Kapitel 2)";
        case '3': return "Bibliotheksfunktionen (Kapitel 3)";
        case '4': return "Ger\xc3\xa4te & Treiber (Kapitel 4)";
        case '5': return "Dateiformate (Kapitel 5)";
        case '6': return "Spiele (Kapitel 6)";
        case '7': return "Allgemeines (Kapitel 7)";
        case '8': return "Systemverwaltung (Kapitel 8)";
        case '9': return "Kernel-Schnittstellen (Kapitel 9)";
        default:  return "Q9-OS Handbuch";
        }
    }
    switch (sec) {
    case '1': return "System Commands (Section 1)";
    case '2': return "System Calls (Section 2)";
    case '3': return "Library Functions (Section 3)";
    case '4': return "Devices & Drivers (Section 4)";
    case '5': return "File Formats (Section 5)";
    case '6': return "Games (Section 6)";
    case '7': return "Miscellaneous (Section 7)";
    case '8': return "System Administration (Section 8)";
    case '9': return "Kernel Internals (Section 9)";
    default:  return "Q9-OS Manual";
    }
}

static void build_man_header(const char *path, char left_buf[64], struct md_header *hdr)
{
    const char *base = strrchr(path, '/');
    const char *dot;
    char sec = 0;
    int is_de = (strstr(path, "/DE/") != NULL || strstr(path, "/de/") != NULL);
    size_t i = 0;

    base = base ? (base + 1) : path;
    dot = strrchr(base, '.');
    if (dot && dot[1] >= '1' && dot[1] <= '9' && dot[2] == 0) {
        sec = dot[1];
    } else {
        dot = base + strlen(base);
    }
    while (base + i < dot && i < 56) {
        left_buf[i] = (char)toupper((unsigned char)base[i]);
        i++;
    }
    if (sec) {
        left_buf[i++] = '(';
        left_buf[i++] = sec;
        left_buf[i++] = ')';
    }
    left_buf[i] = 0;

    hdr->left = left_buf;
    hdr->right = section_title(sec, is_de);
    hdr->footer = "Q9-OS";
    hdr->skip_first_h1 = 1;
}

static int pager_disabled(void)
{
    const char *p = getenv("PAGER");
    if (!p || !*p) return 0;
    return (strcmp(p, "cat") == 0 || strcmp(p, "none") == 0 || strcmp(p, "0") == 0);
}

static int show_file(const char *path, int raw, int no_pager)
{
    int value;
    int previous = 0;
    FILE *file = fopen(path, "r");

    if (file == NULL) {
        u_fail("man", "cannot open", path, 0);
        return 1;
    }
    if (!raw) {
        char left_buf[64];
        struct md_header hdr;
        build_man_header(path, left_buf, &hdr);
#if Q9_TOOL_RUNTIME
        if (isatty(1) && !no_pager && !pager_disabled()) {
            struct pager_tty tty;
            int rows = 0;
            int cols = 0;
            char *buf = NULL;
            size_t len = 0;

            pager_tty_open(&tty);
            if (!pager_detect_size(&tty, &rows, &cols)) {
                const char *er = getenv("TERMROWS");
                const char *ec = getenv("TERMCOLS");
                if (!er || !*er) er = getenv("LINES");
                if (!ec || !*ec) ec = getenv("COLUMNS");
                rows = er ? pager_parse_pos(er) : 0;
                cols = ec ? pager_parse_pos(ec) : 0;
            }
            if (rows < 4) rows = PAGER_DEFAULT_LINES + 1;
            if (cols < 20 || cols > 400) cols = 80;

            if (md_render_file_buf(file, 1, &hdr, cols, &buf, &len)) {
                struct pager_buf lb;
                pager_buf_index_mem(&lb, buf, len);
                pager_run(&lb, &tty, rows - 1, 1);
                pager_buf_free(&lb);
                free(buf);
                pager_tty_close(&tty);
                fclose(file);
                return 0;
            }
            pager_tty_close(&tty);
        }
        if (isatty(1)) fputs("\033[H\033[2J", stdout);
#else
        (void)no_pager;
#endif
        md_render_file_ex(file, stdout, 1, &hdr);
        fclose(file);
        return 0;
    }
    // pages may have LF or CR LF line ends: the terminal gets CR
    while ((value = fgetc(file)) != EOF) {
        if (value == '\012') {
            if (previous != '\015') putchar('\015');
        } else {
            putchar(value);
        }
        previous = value;
    }
    fclose(file);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    name_line
// Description: One-line description of a page: the first line after "NAME" (or the first line
//              containing " - "), without leading blanks.
// Parameter:   const char *path                        page file
//              char *out                               receives the line (256 bytes)
// Return:      int                                     1 if found
//-------------------------------------------------------------------------------------------------
static int name_line(const char *path, const char *base, char *out)
{
    char line[256];
    char fallback[256];
    char *start;
    char *end;
    int after_name = 0;
    int lines = 0;
    FILE *file = fopen(path, "r");

    fallback[0] = 0;
    if (file == NULL) return 0;
    while (lines++ < NAME_SCAN_LINES && fgets(line, sizeof line, file) != NULL) {
        end = line + strlen(line);
        while (end > line && (end[-1] == '\015' || end[-1] == '\012' || end[-1] == ' ')) {
            --end;
            *end = 0;
        }
        start = line;
        while (*start == ' ' || *start == '\t') ++start;
        if (strcmp(start, "NAME") == 0) {
            after_name = 1;
            continue;
        }
        if ((after_name && *start) || strstr(start, " - ") != NULL) {
            strcpy(out, start);
            fclose(file);
            return 1;
        }
        if (fallback[0] == 0 && *start != 0 && *start != '#' && *start != '-' &&
            *start != '`' && strncmp(start, "German version:", 15) != 0) {
            strncpy(fallback, start, sizeof fallback - 1);
            fallback[sizeof fallback - 1] = 0;
        }
    }
    fclose(file);
    if (fallback[0] != 0) {
        if (base != NULL && strlen(base) + strlen(fallback) + 4 < 256)
            sprintf(out, "%s - %s", base, fallback);
        else
            strcpy(out, fallback);
        return 1;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    contains
// Description: Case-insensitive substring test.
// Parameter:   const char *text                        text
//              const char *word                        searched word
// Return:      int                                     1 if text contains word
//-------------------------------------------------------------------------------------------------
static int contains(const char *text, const char *word)
{
    const char *a;
    const char *b;

    for (; *text; ++text) {
        a = text;
        b = word;
        while (*a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
            ++a;
            ++b;
        }
        if (*b == 0) return 1;
    }
    return *word == 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    search_pages
// Description: Print the description of every page whose name equals (-f) or whose description
//              contains (-k) a word.
// Parameter:   const char *word                        name or keyword
//              int exact                               1: -f (name), 0: -k (keyword)
// Return:      int                                     number of matches
//-------------------------------------------------------------------------------------------------
static int same_ci(const char *a, const char *b)
{
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        ++a;
        ++b;
    }
    return *a == *b;
}

static int search_pages(const char *word, int exact)
{
    DIR *directory;
    struct direct *found;
    char path[U_PATH_MAX];
    char base[34];
    char description[256];
    char seen[64][34];
    int nseen = 0;
    char *dot;
    int index;
    int matches = 0;

    for (index = 0; index < Q9G.dir_count; ++index) {
        directory = opendir(Q9G.dirs[index]);
        if (directory == NULL) continue;
        while ((found = readdir(directory)) != NULL) {
            int dup = 0;
            int s;
            if (found->d_name[0] == '.' || found->d_name[0] == 0) continue;
            strcpy(base, found->d_name);
            dot = strchr(base, '.');
            if (dot != NULL) *dot = 0;
            if (exact && !same_ci(base, word)) continue;
            for (s = 0; s < nseen; ++s) {
                if (same_ci(seen[s], base)) { dup = 1; break; }
            }
            if (dup) continue;
            if (!u_join(path, Q9G.dirs[index], found->d_name) || !name_line(path, base, description)) continue;
            if (!exact && !contains(description, word) && !contains(base, word)) continue;
            if (nseen < 64) strcpy(seen[nseen++], base);
            printf("%s" U_NL, description);
            ++matches;
        }
        closedir(directory);
    }
    if (matches == 0) printf("%s: nothing appropriate." U_NL, word);
    return matches;
}

//-------------------------------------------------------------------------------------------------
// Function:    is_section
// Description: Check whether an argument is a section ("1" ... "9", optionally with letters).
// Parameter:   const char *text                        argument
// Return:      int                                     1 for a section
//-------------------------------------------------------------------------------------------------
static int is_section(const char *text)
{
    return text[0] >= '1' && text[0] <= '9' && (text[1] == 0 || isalpha((unsigned char)text[1]));
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and display, locate or search the pages.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 if a page is missing,
//                                                      2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *text;
    const char *section = NULL;
    const char *list = NULL;
    const char *lang_opt = NULL;
    char lang[16];
    char fallback[16];
    char path[U_PATH_MAX];
    char command[U_PATH_MAX];
    int keyword = 0;
    int whatis = 0;
    int where = 0;
    int raw = 0;
    int no_pager = 0;
    int names = 0;
    int status = 0;
    int arg;

    memset(&Q9G, 0, sizeof Q9G);                // the tool storage is not cleared (x86, ESP32)
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text[0] != '-') continue;
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'f': whatis = 1; break;
            case 'k': keyword = 1; break;
            case 'p': no_pager = 1; break;
            case 'r': raw = 1; break;
            case 'w': where = 1; break;
            case 'L':
                lang_opt = text[1] != 0 ? text + 1 : (arg + 1 < argc ? argv[++arg] : NULL);
                if (lang_opt == NULL) {
                    fputs("man: option -L needs a language code" U_NL, stderr);
                    return 2;
                }
                text = " ";
                break;
            case 'M':
                list = text[1] != 0 ? text + 1 : (arg + 1 < argc ? argv[++arg] : NULL);
                if (list == NULL) {
                    fputs("man: option -M needs a path" U_NL, stderr);
                    return 2;
                }
                text = " ";
                break;
            default: return u_bad_option("man", *text);
            }
            if (*text == ' ') break;
        }
    }
    if (lang_opt == NULL) lang_opt = getenv("LANGUAGE");
    norm_lang(lang_opt, lang);
    norm_lang(getenv("LANGDEFAULT"), fallback);
    if (fallback[0] == 0) strcpy(fallback, "EN");
    if (list == NULL) list = getenv("MANPATH");
    set_dirs(list != NULL ? list : "/dd/SYS/MAN", lang, fallback);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (strcmp(text, "-M") == 0 || strcmp(text, "-L") == 0) { ++arg; continue; }
        if (text[0] == '-') continue;
        if (!keyword && !whatis && section == NULL && names == 0 && arg + 1 < argc && is_section(text)) {
            section = text;
            continue;
        }
        ++names;
        if (keyword || whatis) {
            if (search_pages(text, whatis) == 0) status = 1;
            continue;
        }
        if (find_page(text, section, path)) {
            if (where) printf("%s" U_NL, path);
            else if (show_file(path, raw, no_pager) != 0) status = 1;
            continue;
        }
        if (where || strlen(text) + 4 >= sizeof command || strchr(text, ' ') != NULL) {
            printf("No manual entry for %s" U_NL, text);
            status = 1;
            continue;
        }
        printf("No manual entry for %s; usage of the command:" U_NL U_NL, text);
        fflush(stdout);
        sprintf(command, "%s -?", text);
        if (system(command) != 0) status = 1;
    }
    if (names == 0) {
        fputs("What manual page do you want?" U_NL "For example, try 'man man'." U_NL, stderr);
        return 2;
    }
    return status;
}
