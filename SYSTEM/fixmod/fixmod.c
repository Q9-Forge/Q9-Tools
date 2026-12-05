//-------------------------------------------------------------------------------------------------
// File:        fixmod.c
//
// Description: Edit Q9 module headers (revision, edition, permissions, stack size)
//              and update the module CRC and header parity.
// Owner:       afoe / cla
// Version:     0.12
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-05| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Reword usage and diagnostic messages                                     | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../include/q9_module_file.h"

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the command syntax and options.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   fixmod [<opts>] {<module>}\015", stdout);
    fputs("Purpose: recompute module CRC/parity or update header fields\015", stdout);
    fputs("     -u             recompute module CRC and header parity\015", stdout);
    fputs("     -ur[=]rev      set module revision number\015", stdout);
    fputs("     -ue[=]edition  set module edition number\015", stdout);
    fputs("     -up[=]perm     set module access permission bits (hex)\015", stdout);
    fputs("     -us[=]size     set program stack size (hex)\015", stdout);
    fputs("     -?             show this help message\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    value
// Description: Return the value of an option given as -xx=v, -xxv or -xx v.
// Parameter:   const char *arg                         current argument
//              const char *key                         option name (not used)
//              int *argc                               remaining arguments, updated if consumed
//              char ***argv                            argument pointer, advanced likewise
// Return:      const char *                            option value, NULL if missing
//-------------------------------------------------------------------------------------------------
static const char *value(const char *arg, const char *key, int *argc, char ***argv)
{
    (void)key;
    if (arg[3] == '=') return arg + 4;
    if (arg[3] != 0) return arg + 3;
    if (*argc > 0) { *argc = *argc - 1; *argv = *argv + 1; return **argv; }
    return (const char *)0;
}

//-------------------------------------------------------------------------------------------------
// Function:    number
// Description: Parse a hexadecimal number.
// Parameter:   const char *s                           input string
//              unsigned long *out                      receives the value
// Return:      int                                     1 if the whole string is a number
//-------------------------------------------------------------------------------------------------
static int number(const char *s, unsigned long *out)
{
    char *end;
    *out = strtoul(s, &end, 16);
    return s[0] != 0 && *end == 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    edit_one
// Description: Apply the requested header changes to one module file and rewrite
//              its CRC and header parity.
// Parameter:   const char *name                        module file
//              int update                              1 to rewrite CRC and parity
//              int have_rev                            1 to change the revision
//              unsigned long rev                       new revision
//              int have_ed                             1 to change the edition
//              unsigned long edition                   new edition
//              int have_perm                           1 to change the permissions
//              unsigned long perm                      new access permissions
//              int have_stack                          1 to change the stack size
//              unsigned long stack                     new stack size in bytes
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int edit_one(const char *name, int update, int have_rev, unsigned long rev,
                    int have_ed, unsigned long edition, int have_perm,
                    unsigned long perm, int have_stack, unsigned long stack)
{
    FILE *fp;
    unsigned char prefix[24];
    unsigned char *image;
    int little;
    unsigned int type;
    unsigned long size;

    fp = fopen(name, "r+b");
    if (!fp) { fprintf(stderr, "unable to open \"%s\"\015", name); return 1; }
    if (fread((char *)prefix, 1, sizeof prefix, fp) != sizeof prefix) { fclose(fp); return 1; }
    little = q9_mbyteorder(prefix);
    if (little < 0) { fclose(fp); fputs("invalid module sync bytes\015", stderr); return 1; }
    size = q9_mget32(prefix + 4, little);
    type = q9_mget16(prefix + 18, little) >> 8;
    if (size < (unsigned long)(little ? 91 : 51) || size > 0x1000000UL ||
        (have_stack && (type != 1 && type != 2)) || (have_stack && size < (unsigned long)(little ? 91 : 67))) {
        fprintf(stderr, "incomplete or invalid module \"%s\"\015", name);
        fclose(fp); return 1;
    }
    image = (unsigned char *)malloc((size_t)size);
    if (!image) { fclose(fp); return 1; }
    rewind(fp);
    if (fread(image, 1, (size_t)size, fp) != (size_t)size) {
        free(image); fclose(fp); return 1;
    }
    /* Header offsets: 16 access permissions, 20 attributes/revision, 22 edition.
       The stack size lies at 60 in a big-endian (68000) module header and at
       48 in a little-endian one. */
    if (have_rev) q9_mput16(image + 20, (q9_mget16(image + 20, little) & 0xff00U) | (rev & 255U), little);
    if (have_ed) q9_mput16(image + 22, edition, little);
    if (have_perm) q9_mput16(image + 16, perm, little);
    if (have_stack) q9_mput32(image + (little ? 48 : 60), stack, little);
    if (update || have_rev || have_ed || have_perm || have_stack) {
        if (q9_msetcrc(image, size, little)) { free(image); fclose(fp); return 1; }
        rewind(fp);
        if (fwrite(image, 1, (size_t)size, fp) != (size_t)size) {
            free(image); fclose(fp); return 1;
        }
        fflush(fp);
        puts(name);
    }
    free(image);
    fclose(fp);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and edit each named module.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    int update = 0, have_rev = 0, have_ed = 0, have_perm = 0, have_stack = 0;
    int status = 0, names = 0;
    unsigned long rev = 0, edition = 0, perm = 0, stack = 0, parsed;
    while (--argc > 0) {
        const char *arg = *++argv, *v;
        if (!strcmp(arg, "-?")) { usage(); return 0; }
        if (!strcmp(arg, "-u")) { update = 1; continue; }
        if (!strncmp(arg, "-ur", 3) || !strncmp(arg, "-ue", 3) ||
            !strncmp(arg, "-up", 3) || !strncmp(arg, "-us", 3)) {
            v = value(arg, arg, &argc, &argv);
            if (!v || !number(v, &parsed)) { fprintf(stderr, "invalid option value\015"); return 1; }
            if (arg[1] == 'u' && arg[2] == 'r') { rev = parsed; have_rev = 1; }
            else if (arg[2] == 'e') { edition = parsed; have_ed = 1; }
            else if (arg[2] == 'p') { perm = parsed; have_perm = 1; }
            else { stack = parsed; have_stack = 1; }
            continue;
        }
        if (*arg == '-') { fprintf(stderr, "unrecognized option '%c'\015", arg[1]); return 1; }
        ++names;
        if (edit_one(arg, update, have_rev, rev, have_ed, edition, have_perm, perm, have_stack, stack)) status = 1;
        have_rev = 0; have_ed = 0; have_perm = 0; have_stack = 0;
    }
    if (!names) { fputs("no module names\015", stderr); return 1; }
    return status;
}
