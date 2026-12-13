//-------------------------------------------------------------------------------------------------
// File:        mfree.c
//
// Description: Display the free system memory and, with -e, the map of free memory segments.
// Owner:       afoe / cla
// Version:     0.13
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-04| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Reword usage and diagnostic messages                                     | gud
// 26-12-05| 0.13| Use fixed-width memory counts and formatting                              | luc
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdint.h>
#include "../../include/q9_error.h"
#include <string.h>
#include <types.h>

// Results of F$GBlkMp, stored by the assembler wrapper q9_gblkmp (q9_gblkmp.a):
// minimum_block = smallest allocation size, fragments = number of free memory segments,
// total_ram = RAM found at startup, total_free = currently free RAM (all sizes in bytes).
struct q9_gblkmp_info {
    u_int32 minimum_block;
    u_int32 fragments;
    u_int32 total_ram;
    u_int32 total_free;
};

extern error_code q9_gblkmp(void *, struct q9_gblkmp_info *);

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   mfree [<opt>]\015", stdout);
    fputs("Purpose: show free system RAM and memory segment map\015", stdout);
    fputs("     -e       show detailed table of free memory segments\015", stdout);
    fputs("     -s       show memory totals summary\015", stdout);
}

#if defined(__Q9_NATIVE64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
static void print_memory_size(u_int32 bytes)
{
    /* Binary units, matching the allocator's byte counts. Split the quotient
       and remainder to keep the whole and fractional parts explicit. */
    uint64_t scale;
    uint64_t hundredths;
    uint32_t whole;
    uint32_t fraction;
    const char *unit;
    if (bytes < 1024) {
        printf("%u B\015", (unsigned int)bytes);
        return;
    }
    if (bytes >= UINT32_C(1073741824)) { scale = UINT64_C(1073741824); unit = "GB"; }
    else if (bytes >= UINT32_C(1048576)) { scale = UINT64_C(1048576); unit = "MB"; }
    else { scale = UINT64_C(1024); unit = "KB"; }
    hundredths = ((uint64_t)bytes / scale) * 100 +
                 (((uint64_t)bytes % scale) * 100 + scale / 2) / scale;
    whole = (uint32_t)(hundredths / 100);
    fraction = (uint32_t)(hundredths % 100);
    printf("%u.%02u %s\015", (unsigned int)whole, (unsigned int)fraction, unit);
}
#endif

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line, read the system memory map and print the summary
//              and/or the free memory map.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    int extended;
    int summary;
    u_int32 block_map[256];
    struct q9_gblkmp_info map_info;
    error_code error;
    unsigned int index;

    extended = 0;
    summary = 0;
    while (--argc > 0) {
        ++argv;
        if (strcmp(*argv, "-?") == 0) {
            usage();
            return 0;
        } else if (strcmp(*argv, "-e") == 0) {
            extended = 1;
        } else if (strcmp(*argv, "-s") == 0) {
            summary = 1;
        } else if (**argv == '-') {
            fprintf(stderr, "unrecognized option '%c'\015", (*argv)[1]);
            return 1;
        } else {
            fputs("unexpected command argument\015", stderr);
            return 1;
        }
    }

    /* block_map receives (address, size) pairs of the free segments: 128 pairs in
       1024 bytes, the buffer size q9_gblkmp passes to F$GBlkMp. */
    error = q9_gblkmp(block_map, &map_info);
    if (error != 0) {
        fprintf(stderr, "can't get block map (error " Q9_ERROR_FORMAT ")\015",
                Q9_ERROR_ARGS(error));
        return 1;
    }
#if defined(__Q9_NATIVE64__) || defined(__Q9_XTENSA__) || defined(__Q9_X86__)
    if (extended || summary) {
        fputs("Minimum allocation size:    ", stdout); print_memory_size(map_info.minimum_block);
        printf("Number of memory segments: %u\015", map_info.fragments);
        fputs("Total RAM at startup:       ", stdout); print_memory_size(map_info.total_ram);
    }
    fputs("Current total free RAM:     ", stdout); print_memory_size(map_info.total_free);
    if (extended) {
        fputs("\015Free memory map:\015", stdout);
        printf("%-17s %s\015", "Segment Address", "Size of Segment");
        printf("%-17s %s\015", "-----------------", "---------------------------------------");
        for (index = 0; index < map_info.fragments && index < 128; index++)
            if (block_map[index * 2 + 1]) {
#if defined(__Q9_XTENSA__) || defined(__Q9_X86__)
                printf("$%08x         $%08x ", (unsigned int)block_map[index * 2],
                       (unsigned int)block_map[index * 2 + 1]);
#else
                printf("$%08x%08x $%08x%08x ", 0U, (unsigned int)block_map[index * 2],
                       0U, (unsigned int)block_map[index * 2 + 1]);
#endif
                print_memory_size(block_map[index * 2 + 1]);
            }
        if (map_info.fragments > 128) fputs("(map truncated to the first 128 fragments)\015", stdout);
    }
#else
    if (summary || !extended) {
        printf("Current total free RAM:    $%08x\015", (unsigned int)map_info.total_free);
        printf("Total RAM at startup:      $%08x\015", (unsigned int)map_info.total_ram);
        printf("Minimum allocation size:   $%08x\015", (unsigned int)map_info.minimum_block);
    }
    if (extended) {
        fputs("Free memory segments:\015", stdout);
        fputs("   -----------------   ------------------------------   -------   --------\015",
              stdout);
        fputs("    Start Address            Segment Bytes               Color     Prio\015",
              stdout);
        for (index = 0; index < map_info.fragments && index < 128; ++index)
            if (block_map[index * 2 + 1] != 0)
                printf("    $%08x        $%08x                 system    --\015",
                       (unsigned int)block_map[index * 2], (unsigned int)block_map[index * 2 + 1]);
        if (map_info.fragments>128)
            fputs("    (map truncated to the first 128 fragments)\015",stdout);
    }
#endif
    return 0;
}
