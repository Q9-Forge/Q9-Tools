//-------------------------------------------------------------------------------------------------
// File:        dump.c
//
// Description: Show the contents of a file, device or memory-resident module as a hex/ASCII
//              dump, 16 bytes per line.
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
#include "../../include/q9_error.h"
#include <stdlib.h>
#include <string.h>
#include <modes.h>
#include <module.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   dump [<opts>] <path> [<starting offset>]\015", stdout);
    fputs("Purpose: print hexadecimal and ASCII dump of a file, device or module\015", stdout);
    fputs("     -c        print all lines without collapsing repeated rows\015", stdout);
    fputs("     -s        treat starting offset as a 256-byte sector number\015", stdout);
    fputs("     -m        dump a module loaded in memory\015", stdout);
    fputs("     -x        open path in the execution directory\015", stdout);
    fputs("     -a        (not implemented)\015", stdout);
    fputs("     -k        (not implemented)\015", stdout);
    fputs("     -?        show this help message\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_line
// Description: Print one dump line: offset, up to 16 hex bytes and their ASCII text.
// Parameter:   unsigned long offset                    offset shown at the start of the line
//              const unsigned char *buffer             bytes to show
//              int count                               number of valid bytes in buffer (1..16)
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_line(unsigned long offset, const unsigned char *buffer, int count)
{
    int i;
    printf("%08lx  ", offset);
    for (i = 0; i < 16; ++i) {
        if (i < count) printf("%02x ", buffer[i]);
        else fputs("   ", stdout);
    }
    fputs(" ", stdout);
    for (i = 0; i < count; ++i)
        putchar(buffer[i] >= 32 && buffer[i] < 127 ? buffer[i] : '.');
    putchar('\015');
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and dump the input. -m links the module with _os_link and
//              dumps it from memory, -x opens the file in the execution directory
//              (FAM_EXEC), otherwise the file is read with stdio. A run of identical
//              lines is shown as a single "*" line unless -c is given; -s takes the
//              offset in 256-byte sectors.
// Parameter:   int argc                                count of command line parameters
//              char **argv                             command line parameters
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *path = NULL;
    long offset = 0;
    int sector_mode = 0, no_compress = 0, execution = 0, resident = 0;
    FILE *input;
    unsigned char current[16], previous[16];
    int count, previous_count = -1, repeated = 0;

    while (--argc > 0) {
        ++argv;
        if (!strcmp(*argv, "-?")) { usage(); return 0; }
        if (!strcmp(*argv, "-c")) { no_compress = 1; continue; }
        if (!strcmp(*argv, "-s")) { sector_mode = 1; continue; }
        if (!strcmp(*argv, "-m")) { resident = 1; continue; }
        if (!strcmp(*argv, "-x")) { execution = 1; continue; }
        if (!strcmp(*argv, "-a") || !strcmp(*argv, "-k")) {
            fprintf(stderr, "dump: option %s not implemented\015", *argv);
            return 1;
        }
        if (**argv == '-') { fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]); return 1; }
        if (!path) path = *argv;
        else {
            char *end;
            offset = strtol(*argv, &end, 0);
            if (end == *argv || *end) { fputs("dump: invalid starting offset\015", stderr); return 1; }
        }
    }
    if (!path) { fputs("you must specify input path\015", stderr); return 1; }
    if (offset < 0 || (sector_mode && (unsigned long)offset > (~0UL >> 1) / 256)) {
        fputs("dump: invalid starting offset\015", stderr); return 1;
    }
    if (sector_mode) offset *= 256;
    if (resident) {
#if defined(__Q9_NATIVE64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
        uint64_t index, size;
        if (q9_module_open(path, &index, &size)) {
            fprintf(stderr, "dump: module '%s' not found\015", path); return 1;
        }
        if ((uint64_t)offset >= size) {
            fputs("dump: offset outside module\015", stderr); return 1;
        }
        while ((uint64_t)offset < size) {
            count = size - (uint64_t)offset > 16 ? 16 : (int)(size - (uint64_t)offset);
            if (q9_module_read(index, (uint64_t)offset, current, (uint64_t)count)) {
                fputs("dump: cannot read module\015", stderr); return 1;
            }
            if (!no_compress && previous_count == count && memcmp(previous, current, (size_t)count) == 0) {
                if (!repeated) { fputs("*\015", stdout); repeated = 1; }
            } else {
                print_line((unsigned long)offset, current, count);
                memcpy(previous, current, (size_t)count); previous_count = count; repeated = 0;
            }
            offset += count;
        }
#else
        char *module_name = (char *)path;
        mh_com *header;
        void *module_data;
        u_int16 type_lang, attr_rev;
        error_code error = _os_link(&module_name, &header, &module_data,
                                    &type_lang, &attr_rev);
        if (error != 0) { fprintf(stderr, "can't link '%s' - Error #" Q9_ERROR_FORMAT "\015", path, Q9_ERROR_ARGS(error)); return 1; }
        if (offset < 0 || offset >= header->_msize) return 1;
        {
            const unsigned char *bytes = (const unsigned char *)header + offset;
            long remaining = (long)header->_msize - offset;
            while (remaining > 0) {
                count = remaining > 16 ? 16 : (int)remaining;
                if (!no_compress && previous_count == count && memcmp(previous, bytes, (size_t)count) == 0) {
                    if (!repeated) { fputs("*\015", stdout); repeated = 1; }
                } else {
                    print_line((unsigned long)offset, bytes, count);
                    memcpy(previous, bytes, (size_t)count); previous_count = count; repeated = 0;
                }
                bytes += count; offset += count; remaining -= count;
            }
        }
        return 0;
#endif
        return 0;
    }
    if (execution) {
        path_id input_path;
        u_int32 amount;
        error_code error = _os_open(path, FAM_READ | FAM_EXEC, &input_path);
        if (error != 0) { fprintf(stderr, "unable to open '%s' - Error #" Q9_ERROR_FORMAT "\015", path, Q9_ERROR_ARGS(error)); return 1; }
        if (offset != 0 && _os_seek(input_path, (u_int32)offset) != 0) { _os_close(input_path); return 1; }
        while ((amount = sizeof current, _os_read(input_path, current, &amount)) == 0 && amount > 0) {
            count = (int)amount;
            if (!no_compress && previous_count == count && memcmp(previous, current, (size_t)count) == 0) {
                if (!repeated) { fputs("*\015", stdout); repeated = 1; }
            } else {
                print_line((unsigned long)offset, current, count);
                memcpy(previous, current, (size_t)count); previous_count = count; repeated = 0;
            }
            offset += count;
        }
        _os_close(input_path);
        return 0;
    }
    input = fopen(path, "rb");
    if (!input) { fprintf(stderr, "unable to open '%s'\015", path); return 1; }
    if (fseek(input, offset, 0) != 0) { fclose(input); return 1; }
    while ((count = (int)fread(current, 1, sizeof current, input)) > 0) {
        if (!no_compress && previous_count == count &&
            memcmp(previous, current, (size_t)count) == 0) {
            if (!repeated) { fputs("*\015", stdout); repeated = 1; }
        } else {
            print_line((unsigned long)offset, current, count);
            memcpy(previous, current, (size_t)count);
            previous_count = count;
            repeated = 0;
        }
        offset += count;
    }
    int failed = ferror(input);
    if (fclose(input)) failed = 1;
    return failed ? 1 : 0;
}
