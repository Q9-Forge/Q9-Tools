//-------------------------------------------------------------------------------------------------
// File:        mfree.c
//
// Description: Display the free system memory and, with -e, the map of free memory segments.
// Owner:       afoe / cla
// Version:     0.12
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
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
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
        fprintf(stderr, "can't get block map (error %u)\015",
                (unsigned int)error);
        return 1;
    }
    if (summary || !extended) {
        printf("Current total free RAM:    $%08lx\015",
               (unsigned long)map_info.total_free);
        printf("Total RAM at startup:      $%08lx\015",
               (unsigned long)map_info.total_ram);
        printf("Minimum allocation size:   $%08lx\015",
               (unsigned long)map_info.minimum_block);
    }
    if (extended) {
        fputs("Free memory segments:\015", stdout);
        fputs("   -----------------   ------------------------------   -------   --------\015",
              stdout);
        fputs("    Start Address            Segment Bytes               Color     Prio\015",
              stdout);
        for (index = 0; index < map_info.fragments && index < 128; ++index)
            if (block_map[index * 2 + 1] != 0)
                printf("    $%08lx        $%08lx                 system    --\015",
                       (unsigned long)block_map[index * 2],
                       (unsigned long)block_map[index * 2 + 1]);
        if (map_info.fragments>128)
            fputs("    (map truncated to the first 128 fragments)\015",stdout);
    }
    return 0;
}
