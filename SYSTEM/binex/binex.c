//-------------------------------------------------------------------------------------------------
// File:        binex.c
//
// Description: Convert a binary file into Motorola S-records (S1, S2 or S3 data records).
// Owner:       afoe / cla
// Version:     0.13
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-05| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-11-26| 0.12| Use 2-byte address for S9 and 3-byte address for S8 end records          | gud
// 26-11-26| 0.13| Reword usage and diagnostic messages                                     | gud
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:   binex [<opts>] [<inpath>] [<outpath>]\015", stdout);
    fputs("Purpose: encode binary file as Motorola S-records\015", stdout);
    fputs("     -a[=]hex     starting load address\015", stdout);
    fputs("     -s[=]n       S-record data type (1, 2 or 3)\015", stdout);
    fputs("     -r           overwrite existing output file\015", stdout);
    fputs("     -?           show this help message\015", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    hexnum
// Description: Parse a hexadecimal number.
// Parameter:   const char *s                           text to parse
//              unsigned long *v                        receives the value
// Return:      int                                     1 if the whole text is a hex number, else 0
//-------------------------------------------------------------------------------------------------
static int hexnum(const char *s, unsigned long *v)
{
    char *e;
    *v = strtoul(s, &e, 16);
    return *s != 0 && *e == 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    address_bytes
// Description: Return the length of the address field of an S-record type.
// Parameter:   int type                                S-record type (1-3 data, 7-9 end)
// Return:      int                                     2 for S1/S9, 3 for S2/S8, 4 for S3/S7
//-------------------------------------------------------------------------------------------------
static int address_bytes(int type)
{
    return (type == 1 || type == 9) ? 2 : ((type == 2 || type == 8) ? 3 : 4);
}

//-------------------------------------------------------------------------------------------------
// Function:    record
// Description: Write one S-record: type, byte count, address, data and checksum (one's
//              complement of the byte sum), ended by CR.
// Parameter:   FILE *out                               output file
//              int type                                S-record type (1-3 data, 7-9 end)
//              unsigned long address                   load address of the data
//              const unsigned char *data               data bytes, may be 0 if n is 0
//              int n                                   number of data bytes (at most 16)
// Return:      int                                     0 on success, 1 on write error
//-------------------------------------------------------------------------------------------------
static int record(FILE *out, int type, unsigned long address, const unsigned char *data, int n)
{
    int ab = address_bytes(type), count = ab + n + 1, i;
    unsigned long a = address;
    unsigned int sum = (unsigned int)count;
    fputc('S', out); fputc('0' + type, out);
    fprintf(out, "%02X", count);
    for (i = ab - 1; i >= 0; --i) { unsigned int b = (a >> (i * 8)) & 255; fprintf(out, "%02X", b); sum += b; }
    for (i = 0; i < n; ++i) { fprintf(out, "%02X", data[i]); sum += data[i]; }
    fprintf(out, "%02X\015", (~sum) & 255);
    return ferror(out) ? 1 : 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    end_record
// Description: Write the end record (S9, S8 or S7) that matches the data record type.
// Parameter:   FILE *out                               output file
//              int type                                type of the data records (1, 2 or 3)
//              unsigned long address                   address stored in the end record
// Return:      int                                     0 on success, 1 on write error
//-------------------------------------------------------------------------------------------------
static int end_record(FILE *out, int type, unsigned long address)
{
    int endtype = type == 1 ? 9 : (type == 2 ? 8 : 7);
    return record(out, endtype, address, (const unsigned char *)0, 0);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the command line and convert the input file into S-records, 16 data
//              bytes per record.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 on error
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    const char *inname = 0, *outname = 0;
    FILE *in, *out;
    unsigned long address = 0, value;
    int type = 1, rewrite = 0, n = 0, status = 0;
    unsigned char buf[16];

    while (--argc > 0) {
        const char *arg = *++argv, *v = 0;
        if (!strcmp(arg, "-?")) { usage(); return 0; }
        if (!strcmp(arg, "-r")) { rewrite = 1; continue; }
        if (!strncmp(arg, "-a", 2) || !strncmp(arg, "-s", 2)) {
            v = arg[2] == '=' ? arg + 3 : arg + 2;
            if (!*v && argc > 0) { v = *++argv; --argc; }
            if (!v || !hexnum(v, &value)) { fputs("invalid hexadecimal value\015", stderr); return 1; }
            if (arg[1] == 'a') address = value;
            else { type = (int)value; if (type < 1 || type > 3) { fputs("invalid S-record type\015", stderr); return 1; } }
            continue;
        }
        if (*arg == '-') { fprintf(stderr, "unrecognized option '%c'\015", arg[1]); return 1; }
        if (!inname) inname = arg; else if (!outname) outname = arg; else { fputs("too many paths\015", stderr); return 1; }
    }
    if (!inname) { fputs("no input path\015", stderr); return 1; }
    in = fopen(inname, "rb");
    if (!in) { fprintf(stderr, "unable to open '%s'\015", inname); return 1; }
    if (!outname) outname = "stdout";
    if (!strcmp(outname, "stdout")) out = stdout;
    else {
        if (!rewrite && (out = fopen(outname, "rb")) != 0) { fclose(out); fclose(in); fputs("destination exists\015", stderr); return 1; }
        out = fopen(outname, "wb");
        if (!out) { fclose(in); fprintf(stderr, "can't create '%s'\015", outname); return 1; }
    }
    while ((n = (int)fread(buf, 1, sizeof buf, in)) > 0) {
        if (record(out, type, address, buf, n)) { status = 1; break; }
        address += (unsigned long)n;
    }
    if (!status && end_record(out, type, address)) status = 1;
    if (out != stdout) fclose(out);
    fclose(in);
    return status;
}
