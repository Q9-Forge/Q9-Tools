//-------------------------------------------------------------------------------------------------
// File:        q9_module_file.h
//
// Description: Byte-level access to Q9/68k and Q9/x86 module files (header fields,
//              header parity, module CRC), shared by ident, fixmod and qid.
// Owner:       afoe / cla
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-11-17| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
//---------+-----+--------------------------------------------------------------------------+------

// All functions work on bytes, independent of the compiler's CPU, alignment and byte order.
// Q9/68k modules are big endian with a 48-byte common header; Q9/x86 modules are
// little endian with an 88-byte header. The executable fields (execution offset, data size,
// stack size) are at offsets 48/56/60 (68k) and 36/44/48 (x86). Module names are
// NUL-terminated in both formats.
#ifndef Q9_MODULE_FILE_H
#define Q9_MODULE_FILE_H

//-------------------------------------------------------------------------------------------------
// Function:    q9_mget32
// Description: Read a 32-bit value in the byte order of the module.
// Parameter:   const unsigned char *p                  first byte of the value
//              int little                              1: little endian (x86), 0: big endian (68k)
// Return:      unsigned long                           value
//-------------------------------------------------------------------------------------------------
static unsigned long q9_mget32(const unsigned char *p, int little)
{
    if (little) return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
    return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) | ((unsigned long)p[2] << 8) | (unsigned long)p[3];
}

//-------------------------------------------------------------------------------------------------
// Function:    q9_mget16
// Description: Read a 16-bit value in the byte order of the module.
// Parameter:   const unsigned char *p                  first byte of the value
//              int little                              1: little endian (x86), 0: big endian (68k)
// Return:      unsigned int                            value
//-------------------------------------------------------------------------------------------------
static unsigned int q9_mget16(const unsigned char *p, int little)
{
    return little ? (unsigned int)p[0] | ((unsigned int)p[1] << 8) : ((unsigned int)p[0] << 8) | (unsigned int)p[1];
}

//-------------------------------------------------------------------------------------------------
// Function:    q9_mput16
// Description: Store a 16-bit value in the byte order of the module.
// Parameter:   unsigned char *p                        first byte of the value
//              unsigned int value                      16-bit value
//              int little                              1: little endian (x86), 0: big endian (68k)
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void q9_mput16(unsigned char *p, unsigned int value, int little)
{
    if (little) { p[0] = value; p[1] = value >> 8; }
    else { p[0] = value >> 8; p[1] = value; }
}

//-------------------------------------------------------------------------------------------------
// Function:    q9_mput32
// Description: Store a 32-bit value in the byte order of the module.
// Parameter:   unsigned char *p                        first byte of the value
//              unsigned long value                     32-bit value
//              int little                              1: little endian (x86), 0: big endian (68k)
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void q9_mput32(unsigned char *p, unsigned long value, int little)
{
    if (little) { p[0] = value; p[1] = value >> 8; p[2] = value >> 16; p[3] = value >> 24; }
    else { p[0] = value >> 24; p[1] = value >> 16; p[2] = value >> 8; p[3] = value; }
}

//-------------------------------------------------------------------------------------------------
// Function:    q9_mbyteorder
// Description: Detect the byte order of a module from its 68k/x86 or ARM sync code.
// Parameter:   const unsigned char *p                  start of the module
// Return:      int                                     0 big endian, 1 little endian, -1 no module
//-------------------------------------------------------------------------------------------------
static int q9_mbyteorder(const unsigned char *p)
{
    if (p[0] == 0x4a && p[1] == 0xfc) return 0;
    if (p[0] == 0xfc && p[1] == 0x4a) return 1;
    if (p[0] == 0x79 && p[1] == 0xff) return 1;
    return -1;
}

//-------------------------------------------------------------------------------------------------
// Function:    q9_msetcrc
// Description: Recompute the header parity word and the module CRC in place.
// Parameter:   unsigned char *p                        start of the module
//              unsigned long size                      module size in bytes
//              int little                              1: little endian (x86), 0: big endian (68k)
// Return:      int                                     0 on success, -1 if the module is too small
//-------------------------------------------------------------------------------------------------
static int q9_msetcrc(unsigned char *p, unsigned long size, int little)
{
    unsigned long i, crc = 0xffffffUL;
    unsigned int parity = 0, bit, header = little ? 88 : 48;
    if (size < (unsigned long)header + 3UL) return -1;
    /* Header parity: last header word = one's complement of the XOR of all header words
       before it. */
    for (i = 0; i < (unsigned long)header - 2UL; i += 2) parity ^= q9_mget16(p + i, little);
    q9_mput16(p + header - 2, parity ^ 0xffffU, little);
    /* Module CRC: 24-bit CRC (polynomial $800063, start value $FFFFFF) over all bytes
       except the last three, which receive the complemented CRC, high byte first. */
    for (i = 0; i < size - 3; ++i) {
        crc ^= (unsigned long)p[i] << 16;
        for (bit = 0; bit < 8; ++bit) {
            if (crc & 0x800000UL) crc = ((crc << 1) ^ 0x800063UL) & 0xffffffUL;
            else crc = (crc << 1) & 0xffffffUL;
        }
    }
    crc ^= 0xffffffUL;
    p[size - 3] = crc >> 16; p[size - 2] = crc >> 8; p[size - 1] = crc;
    return 0;
}
#endif
