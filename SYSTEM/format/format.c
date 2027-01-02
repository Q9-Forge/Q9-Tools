//-------------------------------------------------------------------------------------------------
// File:        format.c
//
// Description: Initialize an RBF file system on a block volume (OS-9 "format"). The volume is
//              written through its raw path "<device>@": identification sector, allocation
//              bitmap and an empty root directory. Classic OS-9 RBF (512-byte sectors, up to
//              0xffffff sectors, cluster size from the volume size) or OS-9000 RBF
//              (little-endian, 512-byte blocks). Existing data on the volume is lost.
// Owner:       afoe
// Version:     0.10
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-29| 0.10| Initial version: classic and OS-9000 RBF on native block volumes         | ada
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <modes.h>
#include <sg_codes.h>
#include "../../include/q9_error.h"

#define SECTOR      512U
#define CLASSIC_MAX 0xffffffU           // 24-bit sector numbers

static FILE *raw;
static unsigned char sector[SECTOR];

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   format <device> [<opts>]\015", stdout);
    fputs("Purpose: create an empty RBF file system on a disk volume\015", stdout);
    fputs("     -l=<name>  volume name (default Q9)\015", stdout);
    fputs("     -t=classic classic OS-9 RBF (default)\015", stdout);
    fputs("     -t=os9000  OS-9000 RBF\015", stdout);
    fputs("     -c=<n>     sectors per cluster (classic)\015", stdout);
    fputs("     -r         ready: do not ask before formatting\015", stdout);
    fputs("All data on the device is lost. Example: format /c0 -l=DATA\015", stdout);
}

static int put(unsigned long lsn, const unsigned char *data)
{
    if (fseek(raw, (long)(lsn * SECTOR), SEEK_SET) || fwrite(data, 1, SECTOR, raw) != SECTOR) {
        fprintf(stderr, "format: write error at sector %lu\015", lsn);
        return 1;
    }
    return 0;
}

static void be(unsigned char *p, unsigned n, unsigned long v)
{
    while (n--) { p[n] = (unsigned char)v; v >>= 8; }
}

static void le(unsigned char *p, unsigned n, unsigned long v)
{
    for (unsigned i = 0; i < n; ++i) { p[i] = (unsigned char)v; v >>= 8; }
}

/* classic directory entry: name with bit 7 on the last character, LSN in bytes 29..31 */
static void entry(unsigned char *e, const char *name, unsigned long lsn)
{
    size_t n = strlen(name);
    memcpy(e, name, n);
    e[n - 1] |= 0x80U;
    be(e + 29, 3, lsn);
}

//-------------------------------------------------------------------------------------------------
// Function:    classic
// Description: Write a classic RBF volume of total sectors with the given cluster size.
//-------------------------------------------------------------------------------------------------
static int classic(unsigned long total, unsigned long cluster, const char *label)
{
    unsigned long mapbytes = ((total + cluster - 1) / cluster + 7) / 8;
    unsigned long mapsec = (mapbytes + SECTOR - 1) / SECTOR;
    unsigned long root = (1 + mapsec + cluster - 1) / cluster * cluster;   // first free cluster
    unsigned long data = root + cluster;                                   // root directory data
    unsigned long used = (data + cluster) / cluster;                       // clusters in use
    if (data + cluster > total) { fputs("format: volume too small\015", stderr); return 1; }

    memset(sector, 0, SECTOR);                         // identification sector (LSN 0)
    be(sector + 0, 3, total);
    sector[3] = 1;                                     // DD_TKS
    be(sector + 4, 2, mapbytes);
    be(sector + 6, 2, cluster);
    be(sector + 8, 3, root);
    sector[0x0d] = 0xff;                               // DD_ATT: all permissions
    time_t now = time(0);
    struct tm *t = now ? localtime(&now) : 0;
    if (t) {                                           // DD_DAT: creation date yy mm dd hh mm
        sector[0x1a] = (unsigned char)t->tm_year; sector[0x1b] = (unsigned char)(t->tm_mon + 1);
        sector[0x1c] = (unsigned char)t->tm_mday; sector[0x1d] = (unsigned char)t->tm_hour;
        sector[0x1e] = (unsigned char)t->tm_min;
    }
    size_t n = strlen(label);
    memcpy(sector + 0x1f, label, n);
    sector[0x1f + n - 1] |= 0x80U;
    be(sector + 0x68, 2, SECTOR);                      // DD_LSNSize
    if (put(0, sector)) return 1;

    for (unsigned long s = 0; s < mapsec; ++s) {       // allocation bitmap from LSN 1
        memset(sector, 0, SECTOR);
        for (unsigned long b = 0; b < SECTOR * 8UL; ++b) {
            unsigned long c = s * SECTOR * 8UL + b;
            if (c < used) sector[b / 8] |= (unsigned char)(0x80U >> (b % 8));
        }
        if (put(1 + s, sector)) return 1;
    }

    memset(sector, 0, SECTOR);                         // root file descriptor
    sector[0] = 0xbf;                                  // directory, all permissions
    if (t) memcpy(sector + 3, (unsigned char[5]){(unsigned char)t->tm_year, (unsigned char)(t->tm_mon + 1),
                  (unsigned char)t->tm_mday, (unsigned char)t->tm_hour, (unsigned char)t->tm_min}, 5);
    sector[8] = 1;                                     // link count
    be(sector + 9, 4, 64);                             // two entries
    if (t) memcpy(sector + 13, (unsigned char[3]){(unsigned char)t->tm_year, (unsigned char)(t->tm_mon + 1),
                  (unsigned char)t->tm_mday}, 3);      // FD_DCR: creation date
    be(sector + 16, 3, data);
    be(sector + 19, 2, 1);
    if (put(root, sector)) return 1;
    for (unsigned long s = root + 1; s < data; ++s) {  // rest of the root FD cluster
        memset(sector, 0, SECTOR);
        if (put(s, sector)) return 1;
    }
    for (unsigned long s = 0; s < cluster; ++s) {      // root directory data: ".." and "."
        memset(sector, 0, SECTOR);
        if (!s) { entry(sector, "..", root); entry(sector + 32, ".", root); }
        if (put(data + s, sector)) return 1;
    }
    printf("Classic RBF: %lu sectors, %lu per cluster, %lu bytes free\015", total, cluster,
           (total / cluster - used) * cluster * SECTOR);
    return 0;
}

static unsigned long parity(unsigned char *fd)
{
    unsigned long p = 0xffffffffUL;
    for (unsigned i = 0; i < SECTOR; i += 4)
        p ^= (unsigned long)fd[i] | (unsigned long)fd[i + 1] << 8 | (unsigned long)fd[i + 2] << 16 |
             (unsigned long)fd[i + 3] << 24;
    return p & 0xffffffffUL;
}

//-------------------------------------------------------------------------------------------------
// Function:    os9000
// Description: Write a little-endian OS-9000 RBF volume of total blocks (layout of the OS-9000
//              RAM disk: ident 0, bitmap FD 1, root FD 2, bitmap from block 3).
//-------------------------------------------------------------------------------------------------
static int os9000(unsigned long total, const char *label)
{
    unsigned long mapblocks = (total + SECTOR * 8UL - 1) / (SECTOR * 8UL);
    unsigned long data = 3 + mapblocks;                // first free block: root directory data
    unsigned long now = (unsigned long)time(0) & 0xffffffffUL;
    if (data + 1 > total) { fputs("format: volume too small\015", stderr); return 1; }

    for (unsigned long s = 0; s < mapblocks; ++s) {    // bitmap: blocks 0 .. data in use
        memset(sector, 0, SECTOR);
        for (unsigned long b = 0; b < SECTOR * 8UL; ++b) {
            unsigned long blk = s * SECTOR * 8UL + b;
            if (blk <= data || blk >= total) sector[b / 8] |= (unsigned char)(0x80U >> (b % 8));
        }
        if (put(3 + s, sector)) return 1;
    }

    memset(sector, 0, SECTOR);                         // root directory data: ".." and "."
    memcpy(sector, "..", 2); le(sector + 60, 4, 2);
    memcpy(sector + 64, ".", 1); le(sector + 124, 4, 2);
    if (put(data, sector)) return 1;

    memset(sector, 0, SECTOR);                         // root FD (block 2)
    le(sector + 0, 4, 0xfdb0b0fdUL);
    le(sector + 8, 4, 0x8777UL);                       // directory, rwx for all
    le(sector + 18, 2, 3);                             // links: ".", "..", the volume
    le(sector + 20, 4, 128);
    for (unsigned i = 24; i < 40; i += 4) le(sector + i, 4, now);
    le(sector + 48, 4, data); le(sector + 52, 4, 1);
    le(sector + SECTOR - 8, 4, 2); le(sector + SECTOR - 4, 4, 2);
    le(sector + 4, 4, parity(sector));
    if (put(2, sector)) return 1;

    memset(sector, 0, SECTOR);                         // bitmap FD (block 1)
    le(sector + 0, 4, 0xfdb0b0fdUL);
    le(sector + 18, 2, 1);
    le(sector + 20, 4, mapblocks * SECTOR);
    le(sector + 48, 4, 3); le(sector + 52, 4, mapblocks);
    le(sector + SECTOR - 8, 4, 1); le(sector + SECTOR - 4, 4, 1);
    le(sector + 4, 4, parity(sector));
    if (put(1, sector)) return 1;

    memset(sector, 0, SECTOR);                         // identification block (block 0)
    le(sector + 0, 4, 0xadb0b0adUL);
    le(sector + 4, 4, now);
    le(sector + 8, 4, total);
    le(sector + 20, 2, SECTOR);
    le(sector + 24, 2, 1);                             // RID_FLAG_EPOCH: times since 1970
    le(sector + 28, 4, 1);                             // bitmap FD
    le(sector + 40, 4, 2);                             // root FD
    le(sector + 48, 4, now); le(sector + 52, 4, now);
    memcpy(sector + 56, label, strlen(label));
    sector[88] = 'L';
    if (put(0, sector)) return 1;
    printf("OS-9000 RBF: %lu blocks, %lu bytes free\015", total, (total - data - 1) * SECTOR);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *device = 0, *label = "Q9";
    int ready = 0, os9k = 0;
    unsigned long cluster = 0;
    for (int i = 1; i < argc; ++i) {
        const char *a = argv[i];
        if (!strcmp(a, "-?")) { usage(); return 0; }
        if (!strcmp(a, "-r")) ready = 1;
        else if (!strncmp(a, "-l=", 3) && a[3]) label = a + 3;
        else if (!strcmp(a, "-t=classic")) os9k = 0;
        else if (!strcmp(a, "-t=os9000")) os9k = 1;
        else if (!strncmp(a, "-c=", 3)) cluster = strtoul(a + 3, 0, 10);
        else if (a[0] == '-') { fprintf(stderr, "format: unknown option '%s'\015", a); return 1; }
        else if (!device) device = a;
        else { fputs("format: only one device\015", stderr); return 1; }
    }
    if (!device || device[0] != '/' || strlen(device) > 32) { usage(); return 1; }
    size_t n = strlen(label);
    if (n > (os9k ? 31U : 32U)) { fputs("format: volume name too long\015", stderr); return 1; }
    for (size_t i = 0; i < n; ++i)
        if (label[i] < 33 || label[i] > 126) { fputs("format: volume name must be printable ASCII\015", stderr); return 1; }

    char path[40];
    snprintf(path, sizeof(path), "%s@", device);
    path_id id;
    u_int32 total = 0;
    error_code err = _os_open(path, FAM_READ, &id);
    if (!err) {
        err = _os_gs_dsize(id, &total);
        _os_close(id);
    }
    if (err) { Q9_REPORTF(err, "format: cannot open %s - ", path); return 1; }

    unsigned long sectors = total;
    if (!os9k && sectors > CLASSIC_MAX) {
        printf("Classic RBF covers the first %lu of %lu sectors (8 GiB).\015", (unsigned long)CLASSIC_MAX, sectors);
        sectors = CLASSIC_MAX;
    }
    if (!os9k) {
        unsigned long need = (sectors + 65535UL * 8 - 1) / (65535UL * 8);
        if (!cluster) cluster = need ? need : 1;
        if (cluster < need || cluster > 65535UL) {
            fprintf(stderr, "format: cluster size must be %lu to 65535 sectors\015", need ? need : 1);
            return 1;
        }
    } else if (cluster) {
        fputs("format: -c is for classic volumes only\015", stderr);
        return 1;
    }

    printf("Format %s: %lu sectors (%lu MiB) as %s RBF, volume name %s\015", device, sectors,
           sectors / 2048UL, os9k ? "OS-9000" : "classic", label);
    if (!ready) {
        char answer[16];
        fputs("All data on the device will be lost. Continue (y/n)? ", stdout);
        fflush(stdout);
        if (!fgets(answer, sizeof(answer), stdin) || (answer[0] != 'y' && answer[0] != 'Y')) {
            fputs("Not formatted.\015", stdout);
            return 1;
        }
    }

    raw = fopen(path, "r+b");
    if (!raw) { fprintf(stderr, "format: cannot write %s\015", path); return 1; }
    int rc = os9k ? os9000(sectors, label) : classic(sectors, cluster, label);
    if (fclose(raw) && !rc) { fputs("format: write error\015", stderr); rc = 1; }
    return rc;
}
