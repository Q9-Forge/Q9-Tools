//-------------------------------------------------------------------------------------------------
// File:        rm.c
//
// Description: Remove files or directories (UNIX rm): force, interactive, recursive, empty
//              directories and verbose mode.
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
// 26-12-13| 0.11| Q9G globals for x86/ESP32; delete directories without SS_Attr (Q9 RBF)  | afoe
//---------+-----+--------------------------------------------------------------------------+------

#include <dir.h>
#include <UNIX/stat.h>
#include "../common/unix.h"

#define MAX_DEPTH       32                      // directory levels removed at most
#define FILE_ATTRIBUTES (S_IREAD | S_IWRITE)    // plain file, owner read and write
#define ERR_PNNF        216                     // QErr$PNNF: path name not found
#define E_UNKNOWN_SERVICE 208                   // QErr$UnkSvc: the manager has no SS_Attr

// Set the attribute bits of an open path (SS_Attr); provided by the C library.
extern error_code _os_ss_attr(path_id path, u_int32 attributes);
extern error_code _os_delete(const char *name, u_int32 mode);

// Command line options.
struct options {
    int force;                  // -f: ignore nonexistent files, never prompt
    int interactive;            // -i: prompt before every removal
    int recursive;              // -r, -R: remove directories and their contents
    int empty_dirs;             // -d: remove empty directories
    int verbose;                // -v: explain what is being done
};

#include "../../include/q9_globals.h"

struct q9_globals {
    struct options options;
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
    fputs("Usage:    rm [-dfiRrv] file ..." U_NL, stdout);
    fputs("Purpose:  remove files or directories" U_NL, stdout);
    fputs("     -d   remove empty directories" U_NL, stdout);
    fputs("     -f   ignore nonexistent files, never prompt" U_NL, stdout);
    fputs("     -i   prompt before every removal" U_NL, stdout);
    fputs("     -r   remove directories and their contents recursively (also -R)" U_NL, stdout);
    fputs("     -v   explain what is being done" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    confirm
// Description: Ask on standard error and read the answer from standard input (-i).
// Parameter:   const char *what                        "remove" or "descend into directory"
//              const char *path                        object
// Return:      int                                     1 for an answer starting with y or Y
//-------------------------------------------------------------------------------------------------
static int confirm(const char *what, const char *path)
{
    char answer[32];

    if (!Q9G.options.interactive) return 1;
    fprintf(stderr, "rm: %s '%s'? ", what, path);
    fflush(stderr);
    if (fgets(answer, sizeof answer, stdin) == NULL) return 0;
    return answer[0] == 'y' || answer[0] == 'Y';
}

//-------------------------------------------------------------------------------------------------
// Function:    remove_directory
// Description: Remove an empty directory: clear its directory attribute, delete it and restore
//              the attributes if the delete fails (the technique of SYSTEM/deldir).
// Parameter:   const char *path                        directory
//              unsigned int mode                       its mode word
// Return:      error_code                              0 on success
//-------------------------------------------------------------------------------------------------
static error_code remove_directory(const char *path, unsigned int mode)
{
    path_id dir;
    error_code error;

    error = _os_open(path, FAM_DIR | FAM_READ, &dir);
    if (error != 0) return error;
    error = _os_ss_attr(dir, FILE_ATTRIBUTES);
    _os_close(dir);
    if (error == E_UNKNOWN_SERVICE) error = 0;  // managers without SS_Attr delete empty directories
    if (error != 0) return error;
    error = _os_delete(path, FAM_WRITE);
    if (error != 0 && _os_open(path, FAM_READ, &dir) == 0) {
        _os_ss_attr(dir, mode & 0xFF);
        _os_close(dir);
    }
    return error;
}

//-------------------------------------------------------------------------------------------------
// Function:    directory_empty
// Description: Check whether a directory holds no entries besides . and ..
// Parameter:   const char *path                        directory
// Return:      int                                     1 if empty, 0 if not, -1 on error
//-------------------------------------------------------------------------------------------------
static int directory_empty(const char *path)
{
    DIR *directory = opendir(path);
    struct direct *found;
    int empty = 1;

    if (directory == NULL) return -1;
    while ((found = readdir(directory)) != NULL) {
        if (found->d_name[0] != 0 && strcmp(found->d_name, ".") != 0 &&
            strcmp(found->d_name, "..") != 0) {
            empty = 0;
            break;
        }
    }
    closedir(directory);
    return empty;
}

//-------------------------------------------------------------------------------------------------
// Function:    remove_path
// Description: Remove one file, or a directory as the options allow.
// Parameter:   const char *path                        file or directory
//              int depth                               recursion depth
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int remove_path(const char *path, int depth)
{
    struct stat info;
    DIR *directory;
    struct direct *found;
    char *names = NULL;
    char *grown;
    size_t used = 0;
    size_t capacity = 0;
    size_t length;
    size_t at;
    char child[U_PATH_MAX];
    error_code error;
    int status = 0;

    if (stat(path, &info) != 0) {
        if (Q9G.options.force) return 0;
        u_fail("rm", "cannot remove", path, ERR_PNNF);
        return 1;
    }
    if (!(info.st_mode & S_IFDIR)) {
        if (!confirm("remove", path)) return 0;
        error = _os_delete(path, FAM_WRITE);
        if (error != 0) {
            u_fail("rm", "cannot remove", path, (int)error);
            return 1;
        }
        if (Q9G.options.verbose) printf("removed '%s'" U_NL, path);
        return 0;
    }
    if (!Q9G.options.recursive) {
        if (!Q9G.options.empty_dirs) {
            fprintf(stderr, "rm: cannot remove '%s': is a directory" U_NL, path);
            return 1;
        }
        if (directory_empty(path) != 1) {
            fprintf(stderr, "rm: cannot remove '%s': directory not empty" U_NL, path);
            return 1;
        }
    } else {
        if (depth >= MAX_DEPTH) {
            fprintf(stderr, "rm: '%s': directories nested too deeply" U_NL, path);
            return 1;
        }
        if (!confirm("descend into directory", path)) return 0;
        // Collect the names first: the directory must not change while it is read.
        directory = opendir(path);
        if (directory == NULL) {
            u_fail("rm", "cannot open directory", path, 0);
            return 1;
        }
        while ((found = readdir(directory)) != NULL) {
            if (found->d_name[0] == 0 || strcmp(found->d_name, ".") == 0 ||
                strcmp(found->d_name, "..") == 0)
                continue;
            length = strlen(found->d_name) + 1;
            if (used + length > capacity) {
                capacity = capacity > 0 ? capacity * 2 : 512;
                while (used + length > capacity) capacity *= 2;
                grown = realloc(names, capacity);
                if (grown == NULL) {
                    fputs("rm: out of memory" U_NL, stderr);
                    status = 1;
                    break;
                }
                names = grown;
            }
            strcpy(names + used, found->d_name);
            used += length;
        }
        closedir(directory);
        for (at = 0; at < used; at += strlen(names + at) + 1) {
            if (!u_join(child, path, names + at)) {
                fprintf(stderr, "rm: path too long below '%s'" U_NL, path);
                status = 1;
                continue;
            }
            status |= remove_path(child, depth + 1);
        }
        if (names != NULL) free(names);
        if (status != 0) return status;
    }
    if (!confirm("remove directory", path)) return 0;
    error = remove_directory(path, info.st_mode);
    if (error != 0) {
        u_fail("rm", "cannot remove directory", path, (int)error);
        return 1;
    }
    if (Q9G.options.verbose) printf("removed directory '%s'" U_NL, path);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and remove every named file.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error, 2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *text;
    int names = 0;
    int status = 0;
    int options_done = 0;
    int arg;

    memset(&Q9G, 0, sizeof Q9G);                // the tool storage is not cleared (x86, ESP32)
    memset(&Q9G.options, 0, sizeof Q9G.options);
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (options_done || text[0] != '-' || text[1] == 0) continue;
        if (strcmp(text, "--") == 0) { options_done = 1; continue; }
        while (*++text) {
            switch (*text) {
            case '?': usage(); return 0;
            case 'd': Q9G.options.empty_dirs = 1; break;
            case 'f': Q9G.options.force = 1; Q9G.options.interactive = 0; break;
            case 'i': Q9G.options.interactive = 1; Q9G.options.force = 0; break;
            case 'r':
            case 'R': Q9G.options.recursive = 1; break;
            case 'v': Q9G.options.verbose = 1; break;
            default: return u_bad_option("rm", *text);
            }
        }
    }
    options_done = 0;
    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (!options_done && strcmp(text, "--") == 0) { options_done = 1; continue; }
        if (!options_done && text[0] == '-' && text[1] != 0) continue;
        ++names;
        if (strcmp(u_base(text), ".") == 0 || strcmp(u_base(text), "..") == 0) {
            fprintf(stderr, "rm: refusing to remove '.' or '..' directory: skipping '%s'" U_NL,
                    text);
            status = 1;
            continue;
        }
        status |= remove_path(text, 0);
    }
    if (names == 0) {
        if (Q9G.options.force) return 0;
        fputs("rm: missing operand" U_NL "Try 'rm -?' for more information." U_NL, stderr);
        return 2;
    }
    return status;
}
