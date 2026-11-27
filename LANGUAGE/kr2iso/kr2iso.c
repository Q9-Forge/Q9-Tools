/*-------------------------------------------------------------------------------------------------
 * File:        kr2iso.c
 *
 * Description: Convert K&R function definitions in a C source file into ANSI C form.
 *              Heuristic text processing, not a full C parser; never overwrites the input file.
 * Owner:       afoe / cla
 * Version:     0.11
 *
 * This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
 *
 * Edition History
 *---------+-----+--------------------------------------------------------------------------+------
 * Date    | Ver.| Description                                                              | By
 *---------+-----+--------------------------------------------------------------------------+------
 * 26-09-08| 0.10| Initial version                                                          | cla
 * 26-11-25| 0.11| File and function headers, comments in English                           | cla
 *---------+-----+--------------------------------------------------------------------------+----*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/*-------------------------------------------------------------------------------------------------
 * Function:    read_file
 * Description: Read a whole file into a newly allocated, NUL-terminated buffer.
 * Parameter:   const char *path                        file name
 *              long *out_len                           receives the byte count, may be NULL
 * Return:      char *                                  buffer (caller frees), NULL on error
 *-----------------------------------------------------------------------------------------------*/
static char *read_file(const char *path, long *out_len)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long len = ftell(f);
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return NULL; }
    char *buf = (char*)malloc((size_t)len + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t r = fread(buf, 1, (size_t)len, f);
    buf[r] = '\0';
    fclose(f);
    if (out_len) *out_len = (long)r;
    return buf;
}

/*-------------------------------------------------------------------------------------------------
 * Function:    write_file
 * Description: Write a buffer to a file, replacing its contents.
 * Parameter:   const char *path                        file name
 *              const char *data                        data to write
 *              long len                                number of bytes to write
 * Return:      int                                     1 on success, 0 on error
 *-----------------------------------------------------------------------------------------------*/
static int write_file(const char *path, const char *data, long len)
{
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    if (fwrite(data, 1, (size_t)len, f) != (size_t)len) { fclose(f); return 0; }
    fclose(f);
    return 1;
}

/*-------------------------------------------------------------------------------------------------
 * Function:    trim_dup
 * Description: Copy a string without leading and trailing white space.
 * Parameter:   const char *s                           input string
 * Return:      char *                                  new string (caller frees)
 *-----------------------------------------------------------------------------------------------*/
static char *trim_dup(const char *s)
{
    while (*s && isspace((unsigned char)*s)) s++;
    if (*s == '\0') { char *r = malloc(1); r[0] = '\0'; return r; }
    const char *e = s + strlen(s) - 1;
    while (e > s && isspace((unsigned char)*e)) e--;
    size_t n = (size_t)(e - s) + 1;
    char *r = malloc(n + 1);
    memcpy(r, s, n);
    r[n] = '\0';
    return r;
}

/*-------------------------------------------------------------------------------------------------
 * Function:    extract_knr_decls
 * Description: Collect the K&R parameter declarations that follow a function header
 *              into one ANSI parameter list such as "int a, char *b".
 * Parameter:   const char *text                        source text
 *              int start_off                           offset just behind the header's ')'
 *              char **mapping_buffer                   receives the list (caller frees), or NULL
 *              int *consumed                           receives the bytes of declarations read
 * Return:      int                                     1 if declarations were found, else 0
 *-----------------------------------------------------------------------------------------------*/
static int extract_knr_decls(const char *text, int start_off, char **mapping_buffer, int *consumed)
{
    const char *p = text + start_off;
    /* scan until first non-empty non-comment line up to a '{' or '}' */
    int max_scan = 8192; /* avoid runaway */
    int scanned = 0;
    char *map = malloc(1024); map[0] = '\0'; size_t mapsz = 1024;
    int first = 1;
    while (*p && scanned < max_scan) {
        /* stop if we hit an opening brace or another function or EOF */
        if (*p == '{' || *p == '}') break;
        /* find end of line */
        const char *e = strchr(p, '\n');
        size_t linelen = e ? (size_t)(e - p) : strlen(p);
        /* quick heuristic: if line contains ';' and an identifier, treat as decl */
        const char *semi = memchr(p, ';', linelen);
        if (semi) {
            /* extract the line up to semicolon */
            size_t tlen = (size_t)(semi - p);
            char *line = (char*)malloc(tlen + 1);
            memcpy(line, p, tlen); line[tlen] = '\0';
            char *ln = trim_dup(line);
            free(line);
            /* Heuristic: split at last identifier token which is the name */
            int i = (int)strlen(ln) - 1;
            while (i >= 0 && (isalnum((unsigned char)ln[i]) || ln[i] == '_' || isspace((unsigned char)ln[i]) || ln[i]=='*' || ln[i]=='[' || ln[i]==']' || ln[i]=='(' || ln[i]==')')) i--;
            /* Now find last identifier */
            int j = (int)strlen(ln) - 1;
            while (j >= 0 && (isspace((unsigned char)ln[j]) || ln[j]==']' || ln[j]=='[')) j--;
            int end = j;
            while (j >= 0 && (isalnum((unsigned char)ln[j]) || ln[j]=='_')) j--;
            int start = j + 1;
            if (end >= start) {
                int namelen = end - start + 1;
                char *name = malloc(namelen + 1);
                memcpy(name, ln + start, namelen); name[namelen] = '\0';
                /* type is ln with name removed */
                char *type = NULL;
                if (start > 0) {
                    type = trim_dup(ln);
                    /* remove the name occurrence from end */
                    int tlen2 = (int)strlen(type);
                    /* set trailing part to '\0' */
                    type[start] = '\0';
                    /* trim again */
                    char *tt = trim_dup(type);
                    free(type);
                    type = tt;
                } else {
                    type = trim_dup("int");
                }
                if (type[0] == '\0') { free(type); type = trim_dup("int"); }
                size_t need = strlen(map) + strlen(type) + 1 + strlen(name) + 4;
                if (need > mapsz) { mapsz = need * 2; map = realloc(map, mapsz); }
                if (!first) strcat(map, ", ");
                strcat(map, type); strcat(map, " "); strcat(map, name);
                first = 0;
                free(name); free(type);
            }
            free(ln);
            /* advance p beyond semicolon line */
            if (!e) { scanned += (int)tlen; p += tlen; break; }
            scanned += (int)(e - p) + 1;
            p = e + 1;
            continue;
        }
        /* otherwise stop scanning declarations */
        break;
    }
    if (first) { free(map); *mapping_buffer = NULL; *consumed = 0; return 0; }
    *mapping_buffer = map; *consumed = scanned; return 1;
}

/*-------------------------------------------------------------------------------------------------
 * Function:    convert_text
 * Description: Rewrite every K&R function header of a source text as an ANSI header.
 * Parameter:   const char *text                        source text
 * Return:      char *                                  converted text (caller frees)
 *-----------------------------------------------------------------------------------------------*/
static char *convert_text(const char *text)
{
    size_t n = strlen(text);
    size_t out_cap = n + 4096;
    char *out = malloc(out_cap);
    size_t out_len = 0;
    size_t i = 0;
    while (i < n) {
        /* copy until we find a line that looks like a K&R header: contains '(' and ')' on same line */
        const char *line_end = strchr(text + i, '\n');
        if (!line_end) line_end = text + n;
        const char *lp = memchr(text + i, '(', (size_t)(line_end - (text + i)));
        if (!lp) {
            /* copy this line */
            size_t seg = (size_t)(line_end - (text + i) + (line_end < text + n ? 1 : 0));
            if (out_len + seg + 1 > out_cap) { out_cap = out_len + seg + 4096; out = realloc(out, out_cap); }
            memcpy(out + out_len, text + i, seg); out_len += seg; i += seg; continue;
        }
        const char *rp = memchr(lp, ')', (size_t)(line_end - lp));
        if (!rp) { size_t seg = (size_t)(line_end - (text + i) + (line_end < text + n ? 1 : 0)); if (out_len + seg + 1 > out_cap) { out_cap = out_len + seg + 4096; out = realloc(out, out_cap); } memcpy(out + out_len, text + i, seg); out_len += seg; i += seg; continue; }
        /* tentative header found - copy left part (ret and name) */
        size_t header_len = (size_t)(rp - (text + i) + 1);
        char *header = malloc(header_len + 1); memcpy(header, text + i, header_len); header[header_len] = '\0';
        /* parse param names inside header between '(' and ')' */
        const char *pstart = lp + 1; size_t params_len = (size_t)(rp - pstart);
        char *params = malloc(params_len + 1); memcpy(params, pstart, params_len); params[params_len] = '\0';
        /* quick skip: if params contains type keywords (int,char,short,long,float,double,struct,union,enum,*) assume it's already ANSI
           else try to find following K&R declarations */
        if (strstr(params, "int") || strstr(params, "char") || strstr(params, "short") || strstr(params, "long") || strstr(params, "float") || strstr(params, "double") || strstr(params, "struct") || strstr(params, "union") || strstr(params, "enum") || strchr(params, '*')) {
            /* copy original header */
            if (out_len + header_len + 1 > out_cap) { out_cap = out_len + header_len + 4096; out = realloc(out, out_cap); }
            memcpy(out + out_len, header, header_len); out_len += header_len; free(header); free(params); i += header_len; continue;
        }
        /* Otherwise look ahead for declarations */
        int consumed = 0; char *mapping = NULL;
        int ok = extract_knr_decls(text, (int)(i + header_len), &mapping, &consumed);
        if (!ok || !mapping) {
            /* couldn't find declarations, copy header and continue */
            if (out_len + header_len + 1 > out_cap) { out_cap = out_len + header_len + 4096; out = realloc(out, out_cap); }
            memcpy(out + out_len, header, header_len); out_len += header_len; free(header); free(params); i += header_len; continue;
        }
        /* build new header: replace params with mapping */
        /* find char* before '(' (return type and function name) */
        char *left = malloc(header_len + 1);
        memcpy(left, header, header_len + 1);
        char *par = strchr(left, '('); if (par) *par = '\0';
        char *ret_and_name = trim_dup(left);
        free(left);
        size_t newh_len = strlen(ret_and_name) + 1 + strlen(mapping) + 2;
        char *newh = malloc(newh_len + 1);
        sprintf(newh, "%s(%s)", ret_and_name, mapping);
        if (out_len + strlen(newh) + 1 > out_cap) { out_cap = out_len + strlen(newh) + 4096; out = realloc(out, out_cap); }
        memcpy(out + out_len, newh, strlen(newh)); out_len += strlen(newh);
        free(newh); free(ret_and_name); free(mapping); free(header); free(params);
        /* skip past consumed declaration lines (but leave the following brace/body intact) */
        i += header_len + consumed;
    }
    out[out_len] = '\0';
    return out;
}

/*-------------------------------------------------------------------------------------------------
 * Function:    main
 * Description: Parse the command line, convert the input file and write the result.
 * Parameter:   int argc                                number of command line arguments
 *              char **argv                             command line arguments
 * Return:      int                                     0 on success, 1 on error
 *-----------------------------------------------------------------------------------------------*/
int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "Usage: kr2iso input_file [output_file]\n");
        fprintf(stderr, "       or: kr2iso input_file -o output_file\n");
        return 1;
    }
    char *input = NULL; char *output = NULL; int i;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-?") || !strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            fprintf(stderr, "Usage: kr2iso input_file [output_file]\n");
            fprintf(stderr, "       or: kr2iso input_file -o output_file\n");
            return 0;
        } else if (!strcmp(argv[i], "-o") && i+1 < argc) { output = argv[++i]; }
        else if (!input) input = argv[i];
        else if (!output) output = argv[i];
    }
    if (!input) { fprintf(stderr, "No input file\n"); return 1; }
    if (output && strcmp(input, output) == 0) { fprintf(stderr, "Refusing to overwrite input file\n"); return 1; }
    long len; char *text = read_file(input, &len); if (!text) { fprintf(stderr, "Cannot read %s\n", input); return 1; }
    char *converted = convert_text(text);
    if (output) {
        if (!write_file(output, converted, (long)strlen(converted))) { fprintf(stderr, "Cannot write %s\n", output); free(text); free(converted); return 1; }
        printf("Wrote %s\n", output);
    } else {
        printf("%s", converted);
    }
    free(text); free(converted);
    return 0;
}
