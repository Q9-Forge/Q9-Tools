//-------------------------------------------------------------------------------------------------
// File:        copy.c
//
// Description: Copy files, optionally verifying the written data.
// Owner:       afoe / cla
// Version:     0.12
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-10| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Reword usage and diagnostic messages                                     | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the command syntax and options.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   copy [<opts>] <srcpath> [<dstpath>|<dir>]\015", stdout);
    fputs("Purpose: copy one or more files to a target path\015", stdout);
    fputs("     -v          read back and verify written files\015", stdout);
    fputs("     -p          suppress output of copied file names\015", stdout);
    fputs("     -a          stop on the first copy error\015", stdout);
    fputs("     -r          overwrite existing target file\015", stdout);
    fputs("     -n          create a new destination file\015", stdout);
    fputs("     -b[=]<n>    copy buffer size in KB\015", stdout);
    fputs("     -z[=]path   read source file names from path or stdin\015", stdout);
    fputs("     -c          (not implemented)\015", stdout);
    fputs("     -f          (not implemented)\015", stdout);
    fputs("     -w=<dir>    (not implemented)\015", stdout);
    fputs("     -x          (not implemented)\015", stdout);
    fputs("     -?          show this help message\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    one
// Description: Copy one file and optionally compare the copy byte by byte.
// Parameter:   const char *src                         source file
//              const char *dst                         destination file
//              int verify                              1 to read back and compare the copy
//              int quiet                               1 to not print the file name
//              size_t size                             buffer size in bytes
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int one(const char *src, const char *dst, int verify, int quiet, size_t size)
{
    FILE *in, *out;
    unsigned char *buffer, *check;
    size_t n, m;

    in = fopen(src, "rb");
    if (!in) { fprintf(stderr, "unable to open '%s'\015", src); return 1; }
    out = fopen(dst, "wb");
    if (!out) { fclose(in); fprintf(stderr, "can't create '%s'\015", dst); return 1; }
    buffer = (unsigned char *)malloc(size);
    check = (unsigned char *)malloc(size);
    if (!buffer || !check) {
        if (buffer) free(buffer);
        if (check) free(check);
        fclose(in); fclose(out); fputs("out of memory for copy buffers\015", stderr); return 1;
    }
    while ((n = fread(buffer, 1, size, in)) > 0) {
        if (fwrite(buffer, 1, n, out) != n) {
            free(buffer); free(check); fclose(in); fclose(out);
            fprintf(stderr, "can't write '%s'\015", dst); return 1;
        }
    }
    if (ferror(in)) {
        free(buffer); free(check); fclose(in); fclose(out);
        fprintf(stderr, "can't read '%s'\015", src); return 1;
    }
    fclose(in); fclose(out);
    if (verify) {
        in = fopen(src, "rb"); out = fopen(dst, "rb");
        if (!in || !out) { if (in) fclose(in); if (out) fclose(out); free(buffer); free(check); return 1; }
        while ((n = fread(buffer, 1, size, in)) > 0) {
            m = fread(check, 1, n, out);
            if (m != n || memcmp(buffer, check, n) != 0) {
                fclose(in); fclose(out); free(buffer); free(check);
                fprintf(stderr, "verification failed for '%s'\015", dst); return 1;
            }
        }
        if (fread(check, 1, 1, out) != 0) {
            fclose(in); fclose(out); free(buffer); free(check);
            fprintf(stderr, "verification failed for '%s'\015", dst); return 1;
        }
        fclose(in); fclose(out);
    }
    free(buffer); free(check);
    if (!quiet) printf("%s\015", dst);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    base_name
// Description: Return the last component of a path name.
// Parameter:   const char *path                        path name
// Return:      const char *                            pointer into path behind the last '/'
//-------------------------------------------------------------------------------------------------
static const char *base_name(const char *path)
{
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

//-------------------------------------------------------------------------------------------------
// Function:    list_copy
// Description: Copy every file named in a list into a directory.
// Parameter:   FILE *list                              open list, one path per line
//              const char *directory                   destination directory
//              int verify                              1 to read back and compare each copy
//              int quiet                               1 to not print the file names
//              int abort_on_error                      1 to stop at the first error
//              size_t size                             buffer size in bytes
// Return:      int                                     0 on success, 1 if a copy failed
//-------------------------------------------------------------------------------------------------
static int list_copy(FILE *list, const char *directory, int verify, int quiet, int abort_on_error, size_t size)
{
    char line[256], target[256];
    int status = 0;
    while (fgets(line, sizeof line, list) != NULL) {
        char *end = line + strlen(line);
        const char *name;
        while (end > line && (end[-1] == '\015' || end[-1] == '\012')) --end;
        *end = 0;
        if (*line == 0) continue;
        name = base_name(line);
        if (directory[strlen(directory) - 1] == '/')
            sprintf(target, "%s%s", directory, name);
        else
            sprintf(target, "%s/%s", directory, name);
        if (one(line, target, verify, quiet, size) != 0) {
            status = 1;
            if (abort_on_error) break;
        }
    }
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and copy the given file or file list.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *source = NULL, *destination = NULL;
    FILE *list = NULL;
    int verify = 0, quiet = 0, abort_on_error = 0, status;
    size_t size = 4096;

    while (--argc > 0) {
        ++argv;
        if (!strcmp(*argv, "-?")) { usage(); return 0; }
        if (!strcmp(*argv, "-v")) { verify = 1; continue; }
        if (!strcmp(*argv, "-p")) { quiet = 1; continue; }
        if (!strcmp(*argv, "-a")) { abort_on_error = 1; continue; }
        if (!strcmp(*argv, "-r") || !strcmp(*argv, "-n") || !strcmp(*argv, "-x")) continue;
        if (!strncmp(*argv, "-b", 2)) {
            const char *value = *argv + 2; long kb;
            if (*value == '=') ++value;
            kb = atol(value);
            if (kb < 1 || kb > 64) { fputs("invalid buffer size for -b\015", stderr); return 1; }
            size = (size_t)kb * 1024; continue;
        }
        if (!strcmp(*argv, "-z")) { list = stdin; continue; }
        if (!strncmp(*argv, "-z=", 3)) {
            list = fopen(*argv + 3, "r");
            if (!list) { fprintf(stderr, "unable to open '%s'\015", *argv + 3); return 1; }
            continue;
        }
        if (**argv == '-') { fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1; }
        if (!source && !list) source = *argv;
        else if (!destination) destination = *argv;
        else { fputs("too many paths\015", stderr); return 1; }
    }
    if (list) {
        if (!destination) { fputs("missing target directory for -z\015", stderr); return 1; }
        status = list_copy(list, destination, verify, quiet, abort_on_error, size);
        if (list != stdin) fclose(list);
        return status;
    }
    if (!source || !destination) { fputs("must specify input and output filename\015", stderr); return 1; }
    return one(source, destination, verify, quiet, size);
}
