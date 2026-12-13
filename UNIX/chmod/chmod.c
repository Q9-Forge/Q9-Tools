//-------------------------------------------------------------------------------------------------
// File:        chmod.c
//
// Description: Change file mode bits (UNIX chmod) with octal or symbolic modes, recursion and
//              reporting of changes. The UNIX classes map to the Q9 attributes: u = owner,
//              o = public, g = group where the target has group bits (otherwise group changes
//              are ignored: there the owner permissions apply to the whole group), a = all.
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
// 26-12-13| 0.11| File-scope variables in struct q9_globals (Q9G) for x86 and ESP32        | afoe
//---------+-----+--------------------------------------------------------------------------+------

#include <dir.h>
#include <UNIX/stat.h>
#include "../common/unix.h"

#define MAX_DEPTH       32      // directory levels followed with -R at most

#ifndef S_IGREAD
#define S_IGREAD        0       // no group bits on this target: group changes have no effect
#define S_IGWRITE       0
#define S_IGEXEC        0
#endif

#define WHO_USER        1       // class bits of a symbolic clause
#define WHO_GROUP       2
#define WHO_OTHER       4

// Set the attribute bits of an open path (SS_Attr); provided by the C library.
extern error_code _os_ss_attr(path_id path, u_int32 attributes);

// Command line options.
struct options {
    int recursive;              // -R
    int changes;                // -c: report only changes
    int quiet;                  // -f: suppress most error messages
    int verbose;                // -v: report every file
};

#include "../../include/q9_globals.h"

struct q9_globals {
    struct options options;
    const char *mode_text;   // mode argument
};
Q9_GLOBALS_DEFINE;

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    chmod [-cfRv] mode file ..." U_NL, stdout);
    fputs("Purpose:  change the permissions of files" U_NL, stdout);
    fputs("     -c   like verbose but report only when a change is made" U_NL, stdout);
    fputs("     -f   suppress most error messages" U_NL, stdout);
    fputs("     -R   change files and directories recursively" U_NL, stdout);
    fputs("     -v   output a diagnostic for every file processed" U_NL, stdout);
    fputs("mode:     octal (e.g. 755) or [ugoa][+-=][rwxX],... (e.g. u+x,go-w)" U_NL, stdout);
    fputs("          u = owner, o = public, a = both; g = group bits where the target" U_NL,
          stdout);
    fputs("          has them (otherwise the owner permissions cover the group)" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    class_bits
// Description: Q9 permission bits selected by classes and rwx flags.
// Parameter:   int who                                 WHO_* bits
//              int read                                1: read
//              int write                               1: write
//              int exec                                1: execute
// Return:      unsigned int                            permission bits
//-------------------------------------------------------------------------------------------------
static unsigned int class_bits(int who, int read, int write, int exec)
{
    unsigned int bits = 0;

    if (who & WHO_USER) {
        if (read) bits |= S_IREAD;
        if (write) bits |= S_IWRITE;
        if (exec) bits |= S_IEXEC;
    }
    if (who & WHO_GROUP) {
        if (read) bits |= S_IGREAD;
        if (write) bits |= S_IGWRITE;
        if (exec) bits |= S_IGEXEC;
    }
    if (who & WHO_OTHER) {
        if (read) bits |= S_IOREAD;
        if (write) bits |= S_IOWRITE;
        if (exec) bits |= S_IOEXEC;
    }
    return bits;
}

//-------------------------------------------------------------------------------------------------
// Function:    new_mode
// Description: Apply the mode argument to a current mode word.
// Parameter:   unsigned int mode                       current mode word
//              unsigned int *result                    receives the new mode word
// Return:      int                                     1 on success, 0 if the mode is invalid
//-------------------------------------------------------------------------------------------------
static int new_mode(unsigned int mode, unsigned int *result)
{
    const char *p = Q9G.mode_text;
    unsigned int all = class_bits(WHO_USER | WHO_GROUP | WHO_OTHER, 1, 1, 1);
    unsigned int bits;
    int digits = 0;
    int value = 0;
    int who;
    int op;
    int read;
    int write;
    int exec;

    if (*p >= '0' && *p <= '7') {
        while (*p >= '0' && *p <= '7') {
            value = value * 8 + (*p++ - '0');
            ++digits;
        }
        if (*p != 0 || digits > 4) return 0;
        // octal digits user, group, other; hexadecimal constants (0x100 = octal 400, ...)
        bits = class_bits(WHO_USER, (value & 0x100) != 0, (value & 0x80) != 0, (value & 0x40) != 0);
        bits |= class_bits(WHO_GROUP, (value & 0x20) != 0, (value & 0x10) != 0, (value & 0x08) != 0);
        bits |= class_bits(WHO_OTHER, (value & 0x04) != 0, (value & 0x02) != 0, (value & 0x01) != 0);
        *result = (mode & ~all) | bits;
        return 1;
    }
    for (;;) {
        who = 0;
        while (*p == 'u' || *p == 'g' || *p == 'o' || *p == 'a') {
            if (*p == 'u') who |= WHO_USER;
            else if (*p == 'g') who |= WHO_GROUP;
            else if (*p == 'o') who |= WHO_OTHER;
            else who |= WHO_USER | WHO_GROUP | WHO_OTHER;
            ++p;
        }
        if (who == 0) who = WHO_USER | WHO_GROUP | WHO_OTHER;
        if (*p != '+' && *p != '-' && *p != '=') return 0;
        while (*p == '+' || *p == '-' || *p == '=') {
            op = *p++;
            read = 0;
            write = 0;
            exec = 0;
            while (*p == 'r' || *p == 'w' || *p == 'x' || *p == 'X') {
                if (*p == 'r') read = 1;
                else if (*p == 'w') write = 1;
                else if (*p == 'x') exec = 1;
                else if ((mode & S_IFDIR) || (mode & class_bits(WHO_USER | WHO_GROUP | WHO_OTHER, 0, 0, 1)))
                    exec = 1;
                ++p;
            }
            bits = class_bits(who, read, write, exec);
            if (op == '+') mode |= bits;
            else if (op == '-') mode &= ~bits;
            else mode = (mode & ~class_bits(who, 1, 1, 1)) | bits;
        }
        if (*p == 0) break;
        if (*p++ != ',') return 0;
    }
    *result = mode;
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    change
// Description: Change the mode of one file and, with -R, of the contents of a directory.
// Parameter:   const char *path                        file or directory
//              int depth                               recursion depth
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int change(const char *path, int depth)
{
    struct stat info;
    DIR *directory;
    struct direct *found;
    char child[U_PATH_MAX];
    char before[11];
    char after[11];
    unsigned int mode;
    path_id handle;
    error_code error;
    int status = 0;

    if (stat(path, &info) != 0) {
        if (!Q9G.options.quiet) u_fail("chmod", "cannot access", path, 0);
        return 1;
    }
    if (!new_mode(info.st_mode, &mode)) {
        fprintf(stderr, "chmod: invalid mode: '%s'" U_NL, Q9G.mode_text);
        return 2;
    }
    error = 0;
    if (mode != info.st_mode) {
        error = _os_open(path, (info.st_mode & S_IFDIR) ? FAM_DIR | FAM_READ : FAM_READ, &handle);
        if (error == 0) {
            error = _os_ss_attr(handle, mode);
            _os_close(handle);
        }
    }
    if (error != 0) {
        if (!Q9G.options.quiet) u_fail("chmod", "changing permissions of", path, (int)error);
        status = 1;
    } else if (Q9G.options.verbose || (Q9G.options.changes && mode != info.st_mode)) {
        u_mode_string(info.st_mode, before);
        u_mode_string(mode, after);
        if (mode != info.st_mode)
            printf("mode of '%s' changed from %s to %s" U_NL, path, before + 1, after + 1);
        else
            printf("mode of '%s' retained as %s" U_NL, path, before + 1);
    }
    if (Q9G.options.recursive && (info.st_mode & S_IFDIR) && depth < MAX_DEPTH) {
        directory = opendir(path);
        if (directory == NULL) {
            if (!Q9G.options.quiet) u_fail("chmod", "cannot read directory", path, 0);
            return 1;
        }
        while ((found = readdir(directory)) != NULL) {
            if (found->d_name[0] == 0 || strcmp(found->d_name, ".") == 0 ||
                strcmp(found->d_name, "..") == 0)
                continue;
            if (u_join(child, path, found->d_name)) status |= change(child, depth + 1);
        }
        closedir(directory);
    }
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and the mode, then change every named file.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error, 2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *text;
    unsigned int probe;
    int names = 0;
    int status = 0;
    int arg;
    int is_option;

    memset(&Q9G, 0, sizeof Q9G);                // the tool storage is not cleared (x86, ESP32)
    memset(&Q9G.options, 0, sizeof Q9G.options);
    Q9G.mode_text = NULL;
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        // "-w" or "-rwx" is a symbolic mode, not an option
        is_option = text[0] == '-' && text[1] != 0 && Q9G.mode_text == NULL &&
                    strchr("rwxX", text[1]) == NULL;
        if (strcmp(text, "-?") == 0) { usage(); return 0; }
        if (!is_option) {
            if (Q9G.mode_text == NULL) Q9G.mode_text = text;
            continue;
        }
        while (*++text) {
            switch (*text) {
            case 'c': Q9G.options.changes = 1; break;
            case 'f': Q9G.options.quiet = 1; break;
            case 'R': Q9G.options.recursive = 1; break;
            case 'v': Q9G.options.verbose = 1; break;
            default: return u_bad_option("chmod", *text);
            }
        }
    }
    if (Q9G.mode_text == NULL) {
        fputs("chmod: missing operand" U_NL "Try 'chmod -?' for more information." U_NL, stderr);
        return 2;
    }
    if (!new_mode(0, &probe)) {
        fprintf(stderr, "chmod: invalid mode: '%s'" U_NL, Q9G.mode_text);
        return 2;
    }
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (text == Q9G.mode_text) continue;
        if (text[0] == '-' && text[1] != 0 && strchr("rwxX", text[1]) == NULL) continue;
        ++names;
        status |= change(text, 0);
    }
    if (names == 0) {
        fprintf(stderr, "chmod: missing operand after '%s'" U_NL, Q9G.mode_text);
        return 2;
    }
    return status > 1 ? 2 : status;
}
