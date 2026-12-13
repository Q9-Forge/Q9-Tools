/* Unaligned file fields. The caller selects the byte order of each value. */
#ifndef Q9_BYTES_H
#define Q9_BYTES_H
#if defined(__GNUC__) || defined(__clang__)
#define Q9_BYTE_FN static __inline__
#else
#define Q9_BYTE_FN static
#endif

//-------------------------------------------------------------------------------------------------
// Function:    q9_mget32
// Description: Read a 32-bit value in the byte order of the module.
// Parameter:   const unsigned char *p                  first byte of the value
//              int little                              1: little endian (x86), 0: big endian (68k)
// Return:      unsigned long                           value
//-------------------------------------------------------------------------------------------------
Q9_BYTE_FN unsigned long q9_mget32(const unsigned char *p, int little)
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
Q9_BYTE_FN unsigned int q9_mget16(const unsigned char *p, int little)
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
Q9_BYTE_FN void q9_mput16(unsigned char *p, unsigned int value, int little)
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
Q9_BYTE_FN void q9_mput32(unsigned char *p, unsigned long value, int little)
{
    if (little) { p[0] = value; p[1] = value >> 8; p[2] = value >> 16; p[3] = value >> 24; }
    else { p[0] = value >> 24; p[1] = value >> 16; p[2] = value >> 8; p[3] = value; }
}

#undef Q9_BYTE_FN
#endif
