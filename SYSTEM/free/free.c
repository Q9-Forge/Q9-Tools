//-------------------------------------------------------------------------------------------------
// File:        free.c
//
// Description: Show the free space of RBF devices: volume name and creation date, capacity,
//              free sectors, the largest free block and the free share of the medium. The values
//              come from sector 0 and the allocation map of the raw device (<device>@); only if
//              the raw device cannot be opened, the free-space status call of the file manager
//              is used.
// Owner:       afoe / cla
// Version:     0.20
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-04| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Accept -s option as advertised in usage                                  | gud
// 26-11-26| 0.13| Reword usage and diagnostic messages                                     | gud
// 26-12-02| 0.14| _os9_gs_free as declared in sg_codes.h; a device name that is a directory | cla
// 26-12-03| 0.20| Read sector 0 and the allocation map of the raw device (the free-space   | ada
//         |     | status call is unknown to the file manager: error 208); -b buffer size,  |
//         |     | several devices                                                          |
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <modes.h>
#include <sg_codes.h>
#include "../../include/q9_error.h"

#ifdef Q9_HAS_VOLUME_SPACE
#include "q9errno.h"
#include <signal.h>
static void print_bytes(uint64_t bytes)
{
    static const char units[][6] = {"bytes", "KiB", "MiB", "GiB", "TiB", "PiB", "EiB"};
    /* Constant shifts only: ESP32 modules link without libgcc (__lshrdi3). */
    unsigned shift = 0;
    unsigned fraction = 0;
    while (bytes >= 1024) {
        fraction = (unsigned)(bytes & 1023);
        bytes >>= 10;
        shift += 10;
    }
    unsigned whole = (unsigned)bytes;
    if (!shift) {
        printf("%u bytes", whole);
        return;
    }
    /* Round the fractional unit to two decimal places. */
    unsigned hundredths = (fraction * 100 + 512) / 1024;
    if (hundredths == 100) {
        ++whole;
        hundredths = 0;
        if (whole == 1024) { whole = 1; shift += 10; }
    }
    printf("%u.%u%u %s", whole, hundredths / 10, hundredths % 10, units[shift / 10]);

}

int main(int argc, char **argv)
{
    int result = 0, devices = 0;
    for (int i = 1; i < argc || !devices; ++i) {
        const char *path = i < argc ? argv[i] : "/dd";
        if (!strcmp(path, "-s")) continue;
        if (path[0] == '-') {
            fputs("Usage: free [-s] [device ...]\r", stdout);
            return strcmp(path, "-?") != 0;
        }
        ++devices;
        path_id fd;
        struct q9_volume_space space;
        error_code err = _os_open(path, FAM_READ | FAM_DIR, &fd);
        if (!err) {
            err = q9_gs_space_cached(fd, &space);
            if (err == Q9_ERR_EAGAIN) {
                fprintf(stderr, "Scanning %s for free space...\r", path);
                do {
                    u_int32 ticks = 1;
                    err = _os_sleep(&ticks);
                    if (err) break;
                    err = q9_gs_space_step(fd, &space);
                } while (err == Q9_ERR_EAGAIN);
                if (err == Q9_ERR_UNKSVC) err = q9_gs_space(fd, &space);
            } else if (err) {
                /* Older managers only implement the regular space request. */
                err = q9_gs_space(fd, &space);
            }
            error_code closed = _os_close(fd);
            if (!err) err = closed;
        }
        if (err) {
            fprintf(stderr, "free: %s - ", path);
            q9_report_error(2,err);
            result = 1;
            continue;
        }
        printf("%s: ", path);
        print_bytes((uint64_t)space.free_units * space.bytes_per_unit);
        fputs(" free of ", stdout);
        print_bytes((uint64_t)space.total_units * space.bytes_per_unit);
        fputs("\r", stdout);
    }
    return result;
}
#else
#define SECTOR0_READ      128        /* bytes of sector 0 that hold the fields used here */
#define DD_TOT            0x00       /* total sectors, 24 bits */
#define DD_MAP            0x04       /* bytes in the allocation map, 16 bits */
#define DD_BIT            0x06       /* sectors per cluster (one map bit), 16 bits */
#define DD_DAT            0x1a       /* creation date: year - 1900, month, day, hour, minute */
#define DD_NAM            0x1f       /* volume name, last character with bit 7 set */
#define DD_NAM_LEN        32
#define DD_LSNSIZE        0x68       /* logical sector size, 16 bits (0 on old media: 256) */
#define DEFAULT_LSNSIZE   256
#define NAME_END_BIT      0x80
#define YEAR_BASE         1900
#define RAW_SUFFIX        '@'
#define DEVICE_NAME_MAX   64
#define DEFAULT_BUFFER_KB 4
#define BYTES_PER_KB      1024
#define BITS_PER_BYTE     8
#define MB                1048576.0
#define PERCENT           100.0
#define HUNDREDTHS        100.0      /* Mb values are cut, not rounded, to two decimals */

static const char *month_names[12] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   free [<opts>] {<device>}\015", stdout);
    fputs("Purpose: show the free space of RBF devices\015", stdout);
    fputs("     -b[=]size  buffer size in KB for reading the allocation map (default 4)\015", stdout);
    fputs("     -s         accepted; no effect\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    be_value
// Description: Read a big-endian value of 1 to 4 bytes.
// Parameter:   const unsigned char *p                  first byte
//              int bytes                               number of bytes
// Return:      unsigned long                           value
//-------------------------------------------------------------------------------------------------
static unsigned long be_value(const unsigned char *p, int bytes)
{
    unsigned long v = 0;
    int i;

    for (i = 0; i < bytes; i++)
        v = (v << BITS_PER_BYTE) | p[i];
    return v;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_name_and_date
// Description: Print the volume name and the creation date from sector 0.
// Parameter:   const unsigned char *s0                 sector 0
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_name_and_date(const unsigned char *s0)
{
    char name[DD_NAM_LEN + 1];
    int i;
    int month;

    for (i = 0; i < DD_NAM_LEN; i++) {
        name[i] = (char)(s0[DD_NAM + i] & ~NAME_END_BIT);
        if (s0[DD_NAM + i] & NAME_END_BIT) { i++; break; }
    }
    name[i] = 0;
    month = s0[DD_DAT + 1];
    if (month >= 1 && month <= 12)
        printf("\"%s\" created on: %s %d, %d\015", name, month_names[month - 1], s0[DD_DAT + 2],
               YEAR_BASE + s0[DD_DAT]);
    else
        printf("\"%s\"\015", name);
}

//-------------------------------------------------------------------------------------------------
// Function:    megabytes
// Description: Convert sectors to megabytes, cut (not rounded) to two decimals.
// Parameter:   unsigned long sectors                   number of sectors
//              unsigned long lsn_size                  bytes per sector
// Return:      double                                  megabytes
//-------------------------------------------------------------------------------------------------
#ifndef __Q9_X86__
static double megabytes(unsigned long sectors, unsigned long lsn_size)
{
    double mb = (double)sectors * (double)lsn_size / MB;
    unsigned long cut = (unsigned long)(mb * HUNDREDTHS);

    return (double)cut / HUNDREDTHS;
}
#else
/* RBF has a 24-bit sector count and a 16-bit sector size. Split the
 * product at 1024 so intermediate values fit in an x86 unsigned long. */
static void megabytes_parts(unsigned long sectors, unsigned long lsn_size,
                            unsigned long *whole, unsigned long *fraction)
{
    unsigned long low = (sectors % 1024UL) * lsn_size;
    unsigned long high = (sectors / 1024UL) * lsn_size + low / 1024UL;
    unsigned long remainder = (high % 1024UL) * 1024UL + low % 1024UL;
    *whole = high / 1024UL;
    *fraction = (remainder * 100UL) / 1048576UL;
}

/* Print the full product without overflowing the 32-bit target type. */
static void print_bytes(unsigned long sectors, unsigned long lsn_size)
{
    unsigned long low = (sectors % 10000UL) * lsn_size;
    unsigned long high = (sectors / 10000UL) * lsn_size + low / 10000UL;
    low %= 10000UL;
    if (high != 0)
        printf("%lu%04lu", high, low);
    else
        printf("%lu", low);
}
#endif

//-------------------------------------------------------------------------------------------------
// Function:    raw_name
// Description: Build the name of the raw device: <device>@ (unchanged if it already ends in @).
// Parameter:   const char *device                      device name, e.g. /dd
//              char *raw                               output, DEVICE_NAME_MAX bytes
// Return:      int                                     0 on success, 1 if the name is too long
//-------------------------------------------------------------------------------------------------
static int raw_name(const char *device, char *raw)
{
    size_t n = strlen(device);

    if (n + 2 > DEVICE_NAME_MAX) return 1;
    strcpy(raw, device);
    if (n == 0 || device[n - 1] != RAW_SUFFIX) {
        raw[n] = RAW_SUFFIX;
        raw[n + 1] = 0;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    scan_map
// Description: Read the allocation map of an open raw device and count the free clusters and the
//              longest run of free clusters (a clear bit is a free cluster, bit 7 of byte 0 is
//              cluster 0; bits beyond the last cluster are ignored).
// Parameter:   path_id path                            raw device, positioned on the map
//              unsigned long map_bytes                 size of the map in bytes
//              unsigned long clusters                  number of clusters of the medium
//              unsigned char *buffer                   read buffer
//              u_int32 buffer_size                     its size in bytes
//              unsigned long *free_clusters            output: free clusters
//              unsigned long *largest                  output: longest free run in clusters
// Return:      error_code                              0 on success
//-------------------------------------------------------------------------------------------------
static error_code scan_map(path_id path, unsigned long map_bytes, unsigned long clusters,
                           unsigned char *buffer, u_int32 buffer_size,
                           unsigned long *free_clusters, unsigned long *largest)
{
    unsigned long cluster = 0, run = 0, done = 0;
    u_int32 count, i;
    error_code err;
    int bit;

    *free_clusters = 0;
    *largest = 0;
    while (done < map_bytes && cluster < clusters) {
        count = buffer_size;
        if (count > map_bytes - done) count = (u_int32)(map_bytes - done);
        err = _os_read(path, buffer, &count);
        if (err != 0) return err;
        if (count == 0) break;
        for (i = 0; i < count && cluster < clusters; i++) {
            for (bit = BITS_PER_BYTE - 1; bit >= 0 && cluster < clusters; bit--) {
                if (buffer[i] & (1 << bit)) {
                    run = 0;
                } else {
                    *free_clusters = *free_clusters + 1;
                    run++;
                    if (run > *largest) *largest = run;
                }
                cluster++;
            }
        }
        done += count;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    free_from_map
// Description: Print the free space of a device from sector 0 and the allocation map of its raw
//              device.
// Parameter:   path_id path                            raw device, opened for reading
//              u_int32 buffer_size                     read buffer size in bytes
// Return:      error_code                              0 on success
//-------------------------------------------------------------------------------------------------
static error_code free_from_map(path_id path, u_int32 buffer_size)
{
    unsigned char s0[SECTOR0_READ];
    unsigned long total, map_bytes, cluster_size, lsn_size, clusters, free_clusters, largest;
    unsigned long free_sectors, largest_sectors;
    unsigned char *buffer;
    u_int32 count = SECTOR0_READ;
#ifdef __Q9_X86__
    unsigned long free_mb, free_frac, total_mb, total_frac, largest_mb, largest_frac;
#else
    double free_mb, total_mb, largest_mb;
#endif
    error_code err;

    err = _os_read(path, s0, &count);
    if (err != 0) return err;
    total = be_value(s0 + DD_TOT, 3);
    map_bytes = be_value(s0 + DD_MAP, 2);
    cluster_size = be_value(s0 + DD_BIT, 2);
    lsn_size = be_value(s0 + DD_LSNSIZE, 2);
    if (lsn_size == 0) lsn_size = DEFAULT_LSNSIZE;
    if (total == 0 || cluster_size == 0 || map_bytes == 0) {
        fputs("sector 0 does not describe an RBF medium\015", stderr);
        return 0;
    }
    clusters = (total + cluster_size - 1) / cluster_size;
    buffer = (unsigned char *)malloc(buffer_size);
    if (buffer == NULL) { fputs("not enough memory for the read buffer\015", stderr); return 0; }
    err = _os_seek(path, (u_int32)lsn_size);
    if (err == 0)
        err = scan_map(path, map_bytes, clusters, buffer, buffer_size, &free_clusters, &largest);
    free(buffer);
    if (err != 0) return err;

    free_sectors = free_clusters * cluster_size;
    largest_sectors = largest * cluster_size;
#ifdef __Q9_X86__
    megabytes_parts(total, lsn_size, &total_mb, &total_frac);
    megabytes_parts(free_sectors, lsn_size, &free_mb, &free_frac);
    megabytes_parts(largest_sectors, lsn_size, &largest_mb, &largest_frac);
#else
    total_mb = megabytes(total, lsn_size);
    free_mb = megabytes(free_sectors, lsn_size);
    largest_mb = megabytes(largest_sectors, lsn_size);
#endif
    print_name_and_date(s0);
    printf("Capacity: %lu sectors (%lu-byte sectors, %lu-sector clusters)\015", total, lsn_size,
           cluster_size);
    printf("%lu free sectors, largest block %lu sectors\015", free_sectors, largest_sectors);
#ifdef __Q9_X86__
    print_bytes(free_sectors, lsn_size);
    fputs(" of ", stdout);
    print_bytes(total, lsn_size);
    printf(" bytes (%lu.%02lu of %lu.%02lu Mb) free on media (%lu%%)\015",
           free_mb, free_frac, total_mb, total_frac,
           (free_sectors * 100UL) / total);
    print_bytes(largest_sectors, lsn_size);
    printf(" bytes (%lu.%02lu Mb) in largest free block\015", largest_mb, largest_frac);
#else
    printf("%lu of %lu bytes (%.2f of %.2f Mb) free on media (%d%%)\015", free_sectors * lsn_size,
           total * lsn_size, free_mb, total_mb, (int)((double)free_sectors * PERCENT / (double)total));
    printf("%lu bytes (%.2f Mb) in largest free block\015", largest_sectors * lsn_size, largest_mb);
#endif
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    free_one
// Description: Show the free space of one device: from the raw device if it can be opened,
//              otherwise with the free-space status call of the file manager.
// Parameter:   const char *device                      device name
//              u_int32 buffer_size                     read buffer size in bytes
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
static int free_one(const char *device, u_int32 buffer_size)
{
    char raw[DEVICE_NAME_MAX];
    u_int32 free_sectors = 0;
    path_id path;
    error_code err;

    if (raw_name(device, raw) != 0) { fprintf(stderr, "device name too long: %s\015", device); return 1; }
    err = _os_open(raw, FAM_READ, &path);
    if (err == 0) {
        err = free_from_map(path, buffer_size);
        _os_close(path);
        if (err != 0) {
            Q9_REPORTF(err, "can't read the allocation map of '%s' - ", raw);
            return 1;
        }
        return 0;
    }
    err = _os_open(device, FAM_READ, &path);
    if (err) err = _os_open(device, FAM_READ | FAM_DIR, &path);
    if (err) {
        Q9_REPORTF(err, "can't open device '%s' - ", device);
        return 1;
    }
    err = _os9_gs_free(path, &free_sectors);
    _os_close(path);
    if (err) {
        Q9_REPORT(err, "can't get free space - ");
        return 1;
    }
    printf("Free sectors: %lu\015", (unsigned long)free_sectors);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and show the free space of every named device.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 if all devices were shown, 1 otherwise
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    u_int32 buffer_size = DEFAULT_BUFFER_KB * BYTES_PER_KB;
    const char *value;
    int i, devices = 0, status = 0;

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-?")) { usage(); return 0; }
        if (!strncmp(argv[i], "-b", 2)) {
            value = argv[i] + 2;
            if (*value == '=') value++;
            if (atoi(value) <= 0) { fprintf(stderr, "illegal buffer size '%s'\015", argv[i]); return 1; }
            buffer_size = (u_int32)atoi(value) * BYTES_PER_KB;
        } else if (!strcmp(argv[i], "-s")) {
            continue;
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "unrecognized option '%s'\015", argv[i]);
            return 1;
        }
    }
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') continue;
        devices++;
        if (free_one(argv[i], buffer_size) != 0) status = 1;
    }
    if (devices == 0) { fputs("missing device name\015", stderr); return 1; }
    return status;
}

#endif
