//-------------------------------------------------------------------------------------------------
// File:        xiz.c
//
// Description: List, test and unpack help picture archives (.xiz). Such an archive holds the
//              pictures that the help texts beside it refer to, packed with LZW or deflate.
//              Builds for the cross-build hosts (macOS, Linux, Windows) and for the Q9-System.
// Owner:       afoe / ada
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-02| 0.10| Initial version                                                          | ada
// 26-12-02| 0.11| Moved to Development; builds for Windows and Q9/68k: no stdarg, stdint,  | ada
//         |     | snprintf or stat needed, directories with Q$MakDir (xiz_q9.a) on Q9;     |
//         |     | memory only through realloc (the Q9 C library has no malloc/free yet)    |
//         |     | and files read without fseek; line end LF everywhere                     |
//---------+-----+--------------------------------------------------------------------------+------

// Archive layout (all numbers 32 bit, little endian):
//
//   header     64 bytes: version (1), number of entries, header size (64), directory size,
//              32 bytes creator text, 16 bytes date text ("YYYY/MM/DD hh:mm")
//   directory  one record per entry: name ending in 0, then six numbers: unpacked size,
//              attributes, date (year << 16 | month << 8 | day), time (hour << 8 | minute),
//              kind (1 for folders, 0 for files), packed size
//   data       the packed files one after the other, in directory order
//
// A folder record (attribute XIZ_ATTR_FOLDER) has no data; the files after it belong to that
// folder until the next folder record. Files before the first folder record belong to the root.
// Each file is packed in one of three ways, recognised by its first bytes:
//
//   LZW        the format of the Unix tool compress (1F 9D, flag byte, codes). Older archives
//              write 0 into the flag byte; such data uses block mode, and the largest code width
//              is found by unpacking until the size matches the directory.
//   deflate    gzip format (1F 8B) with CRC-32 and size at the end.
//   stored     neither of both, packed size equal to unpacked size.
//
// Platforms: _OSK is set by the Q9 C compiler for the Q9-System, _WIN32 on Windows; everything
// else is treated as a POSIX host. Memory is taken only through realloc, because the C library
// of the Q9-System has no malloc and free yet: the LZW tables are made once, and one output
// buffer grows as needed and is used for every file.
// Files are read in steps without fseek, which the Q9 C library does not offer yet. The line
// end is LF everywhere; the Q9 C library uses LF as well.

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_OSK)
// Q9-System: the C library has no <stdint.h> and no binding for creating directories.
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned long uint32_t;
extern int _xiz_makdir(const char *path);   // xiz_q9.a: Q$MakDir, 0 or Q9 error number
#define Q9_ERR_CEF          218         // QErr$CEF: file already exists
#else
#include <stdint.h>
#if defined(_WIN32)
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif
#define XIZ_DIR_MODE        0777        // permissions of new directories (less the umask)
#endif

// Exit status
#define XIZ_EXIT_OK         0           // all entries are fine
#define XIZ_EXIT_FAIL       1           // an entry could not be read, unpacked or written
#define XIZ_EXIT_USAGE      2           // wrong call

// Commands
#define CMD_LIST            0           // show the directory
#define CMD_TEST            1           // unpack every file in memory and check it
#define CMD_EXTRACT         2           // unpack every file to disk

// Result of unpacking one file
#define UNPACK_OK           0           // size (and checksum, if any) correct
#define UNPACK_BADSUM       1           // size correct, checksum wrong
#define UNPACK_FAIL         2           // data could not be unpacked

// Archive header
#define XIZ_VERSION         1u          // the only known archive version
#define XIZ_HDR_SIZE        64u         // size of the archive header
#define XIZ_OFS_VERSION     0u          // header offset: version
#define XIZ_OFS_COUNT       4u          // header offset: number of directory entries
#define XIZ_OFS_HDRSIZE     8u          // header offset: header size
#define XIZ_OFS_DIRSIZE     12u         // header offset: directory size in bytes
#define XIZ_OFS_CREATOR     16u         // header offset: creator text
#define XIZ_CREATOR_LEN     32u         // length of the creator text
#define XIZ_OFS_DATE        48u         // header offset: date text
#define XIZ_DATE_LEN        16u         // length of the date text

// Directory records
#define XIZ_REC_FIELDS      6u          // 32-bit numbers after each entry name
#define XIZ_REC_SIZE        (XIZ_REC_FIELDS * 4u)
#define XIZ_ATTR_FOLDER     0x40000ul   // attribute bit: the entry is a folder
#define XIZ_NAME_MAX        255u        // longest entry name accepted
#define XIZ_PATH_MAX        1024u       // longest output path built
#define XIZ_READ_STEP       65536u      // the archive is read in steps of this size
#define XIZ_NUM_MAX         12u         // digits of the longest number printed
#define XIZ_LINE_MAX        (XIZ_PATH_MAX + 80u) // longest listing line

// LZW data (compress format)
#define LZW_SIG0            0x1Fu       // first byte of LZW data
#define LZW_SIG1            0x9Du       // second byte of LZW data
#define LZW_HDR_SIZE        3u          // signature and flag byte
#define LZW_FLAG_BLOCK      0x80u       // flag: block mode, code LZW_CLEAR empties the table
#define LZW_FLAG_BITS       0x1Fu       // flag: mask of the largest code width
#define LZW_INIT_BITS       9u          // code width at the start and after LZW_CLEAR
#define LZW_MAX_BITS        16u         // largest code width supported
#define LZW_TABLE_SIZE      65536ul     // table entries for LZW_MAX_BITS
#define LZW_LITERALS        256u        // codes below this value are single bytes
#define LZW_CLEAR           256u        // block mode: empty the table
#define LZW_FIRST           257u        // block mode: first free table entry

// gzip and deflate data
#define GZ_SIG0             0x1Fu       // first byte of gzip data
#define GZ_SIG1             0x8Bu       // second byte of gzip data
#define GZ_CM_DEFLATE       8u          // compression method deflate
#define GZ_OFS_CM           2u          // header offset: compression method
#define GZ_OFS_FLAGS        3u          // header offset: flags
#define GZ_HDR_SIZE         10u         // fixed part of the gzip header
#define GZ_TRAILER_SIZE     8u          // CRC-32 and unpacked size at the end
#define GZ_FHCRC            0x02u       // flag: header CRC-16 follows
#define GZ_FEXTRA           0x04u       // flag: extra field follows
#define GZ_FNAME            0x08u       // flag: file name follows
#define GZ_FCOMMENT         0x10u       // flag: comment follows
#define CRC32_POLY          0xEDB88320ul // CRC-32 polynomial, bit-reversed
#define CRC32_INIT          0xFFFFFFFFul // CRC-32 start value and final inversion

#define DEFLATE_STORED      0u          // block type: not packed
#define DEFLATE_FIXED       1u          // block type: fixed Huffman codes
#define DEFLATE_DYNAMIC     2u          // block type: Huffman codes in the block
#define DEFLATE_LITERALS    256         // literal/length symbols below this value are bytes
#define DEFLATE_END_BLOCK   256         // literal/length symbol: end of block
#define DEFLATE_FIRST_LEN   257         // literal/length symbol of the shortest match
#define DEFLATE_NLEN        29u         // number of length symbols
#define DEFLATE_NDIST       30u         // number of distance symbols
#define DEFLATE_MAX_LIT     286u        // literal/length symbols allowed in a dynamic block
#define DEFLATE_FIX_LIT     288u        // literal/length symbols of the fixed code
#define DEFLATE_NCLEN       19u         // number of code length symbols
#define DEFLATE_REP_PREV    16          // code length symbol: repeat the previous length
#define DEFLATE_REP_ZERO    17          // code length symbol: 3..10 zero lengths
#define DEFLATE_STORED_CHK  0xFFFFu     // stored block: length XOR its complement
#define HUF_MAX_BITS        15u         // longest Huffman code

// One directory record
typedef struct {
    char name[XIZ_NAME_MAX + 1];        // entry name
    char folder[XIZ_NAME_MAX + 1];      // folder of a file, empty for the root
    uint32_t size;                      // unpacked size
    uint32_t attr;                      // attributes
    uint32_t date;                      // year << 16 | month << 8 | day
    uint32_t time;                      // hour << 8 | minute
    uint32_t kind;                      // 1 for folders, 0 for files
    uint32_t packed;                    // packed size
    size_t offset;                      // offset of the packed data in the archive
} xiz_entry;

// An archive read into memory
typedef struct {
    const char *path;                   // file name for messages
    uint8_t *data;                      // the whole file
    size_t size;                        // its size in bytes
    uint32_t version;                   // archive version
    uint32_t count;                     // number of directory entries
    char creator[XIZ_CREATOR_LEN + 1];  // creator text without trailing blanks
    char date[XIZ_DATE_LEN + 1];        // date text
    xiz_entry *entry;                   // the directory
} xiz_archive;

// Bit reader for deflate data, lowest bit first
typedef struct {
    const uint8_t *src;                 // packed data
    size_t len;                         // its length in bytes
    size_t pos;                         // next byte to load
    uint32_t buf;                       // bits not used yet
    unsigned cnt;                       // number of bits in buf
    int overrun;                        // set when more bits were asked for than exist
} bit_reader;

// Canonical Huffman code: number of codes per length and the symbols sorted by code
typedef struct {
    uint16_t count[HUF_MAX_BITS + 1];
    uint16_t symbol[DEFLATE_FIX_LIT];
} huffman;

// Deflate tables (RFC 1951, section 3.2.5)
static const uint16_t len_base[DEFLATE_NLEN] = {     // shortest match per length symbol
    3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
    35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258
};
static const uint8_t len_extra[DEFLATE_NLEN] = {     // extra bits per length symbol
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
    3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0
};
static const uint16_t dist_base[DEFLATE_NDIST] = {   // shortest distance per distance symbol
    1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
    257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577
};
static const uint8_t dist_extra[DEFLATE_NDIST] = {   // extra bits per distance symbol
    0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
    7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13
};
static const uint8_t clen_order[DEFLATE_NCLEN] = {   // order of the code length code lengths
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
};

//-------------------------------------------------------------------------------------------------
// Function:    le32
// Description: Read a 32-bit little-endian number.
// Parameter:   const uint8_t *p                        first byte
// Return:      uint32_t                                the number
//-------------------------------------------------------------------------------------------------
static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

//-------------------------------------------------------------------------------------------------
// Function:    copy_text
// Description: Copy a fixed-length text field, stop at the first 0 and drop trailing blanks.
// Parameter:   char *dst                               destination, len + 1 bytes
//              const uint8_t *src                      text field
//              size_t len                              length of the field
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void copy_text(char *dst, const uint8_t *src, size_t len)
{
    size_t n = 0;

    while (n < len && src[n] != 0) {
        dst[n] = (char)src[n];
        n++;
    }
    while (n > 0 && dst[n - 1] == ' ') {
        n--;
    }
    dst[n] = '\0';
}

//-------------------------------------------------------------------------------------------------
// Function:    add_num
// Description: Append a number to a text, at least width characters wide, filled on the left
//              with fill. The Q9 printf has no field widths, so lines are built with these
//              helpers on all platforms.
// Parameter:   char *buf                               text, ended by 0
//              unsigned long v                         number
//              unsigned base                           10 or 16 (upper-case digits)
//              unsigned width                          smallest number of characters
//              char fill                               ' ' or '0'
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void add_num(char *buf, unsigned long v, unsigned base, unsigned width, char fill)
{
    char digits[XIZ_NUM_MAX];
    unsigned n = 0;
    size_t len = strlen(buf);

    do {
        unsigned d = (unsigned)(v % base);

        digits[n] = (char)(d < 10u ? '0' + d : 'A' + (d - 10u));
        n++;
        v /= base;
    } while (v != 0 && n < XIZ_NUM_MAX);
    while (width > n) {
        buf[len] = fill;
        len++;
        width--;
    }
    while (n > 0) {
        n--;
        buf[len] = digits[n];
        len++;
    }
    buf[len] = '\0';
}

//-------------------------------------------------------------------------------------------------
// Function:    add_text
// Description: Append a text, filled on the right with blanks to at least width characters.
// Parameter:   char *buf                               text, ended by 0
//              const char *text                        text to append
//              unsigned width                          smallest number of characters
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void add_text(char *buf, const char *text, unsigned width)
{
    size_t len = strlen(buf);
    unsigned n = 0;

    while (text[n] != '\0') {
        buf[len] = text[n];
        len++;
        n++;
    }
    while (n < width) {
        buf[len] = ' ';
        len++;
        n++;
    }
    buf[len] = '\0';
}

//-------------------------------------------------------------------------------------------------
// Function:    join_path
// Description: Build "a/b" in a buffer, or only b if a is empty.
// Parameter:   char *buf                               receives the path
//              size_t size                             size of buf
//              const char *a                           first part, may be empty
//              const char *b                           second part
// Return:      int                                     0 on success, -1 if buf is too small
//-------------------------------------------------------------------------------------------------
static int join_path(char *buf, size_t size, const char *a, const char *b)
{
    size_t la = strlen(a);
    size_t lb = strlen(b);

    if (la == 0) {
        if (lb + 1u > size) {
            return -1;
        }
        memcpy(buf, b, lb + 1u);
        return 0;
    }
    if (la + 1u + lb + 1u > size) {
        return -1;
    }
    memcpy(buf, a, la);
    buf[la] = '/';
    memcpy(buf + la + 1u, b, lb + 1u);
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    xiz_alloc
// Description: Get or resize memory through realloc, the only allocation call on all platforms.
// Parameter:   void *old                               memory to resize, NULL for new memory
//              size_t n                                number of bytes
// Return:      void *                                  the memory, NULL if there is not enough
//-------------------------------------------------------------------------------------------------
static void *xiz_alloc(void *old, size_t n)
{
#if defined(_OSK)
    return (void *)realloc((char *)old, (int)n);
#else
    return realloc(old, n);
#endif
}

//-------------------------------------------------------------------------------------------------
// Function:    xiz_release
// Description: Give memory back. The Q9 C library has no free yet; there the memory is returned
//              when the process ends.
// Parameter:   void *p                                 memory from xiz_alloc, may be NULL
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void xiz_release(void *p)
{
#if defined(_OSK)
    (void)p;
#else
    free(p);
#endif
}

//-------------------------------------------------------------------------------------------------
// Function:    sys_reason
// Description: Text for the last failed file operation.
// Parameter:   void                                    no parameter
// Return:      const char *                            reason, from errno where it exists
//-------------------------------------------------------------------------------------------------
static const char *sys_reason(void)
{
#if defined(_OSK)
    return "file system error";
#else
    return strerror(errno);
#endif
}

static uint8_t *out_buf = NULL;         // output buffer used for every file
static size_t out_cap = 0;              // its size in bytes
static uint16_t *lzw_prefix = NULL;     // LZW table: prefix code of each entry
static uint8_t *lzw_suffix = NULL;      // LZW table: last byte of each entry
static uint8_t *lzw_stack = NULL;       // LZW: bytes of one code in reverse order

//-------------------------------------------------------------------------------------------------
// Function:    out_buffer
// Description: Make the output buffer at least n bytes large.
// Parameter:   size_t n                                bytes needed
// Return:      uint8_t *                               the buffer, NULL if there is not enough
//                                                      memory
//-------------------------------------------------------------------------------------------------
static uint8_t *out_buffer(size_t n)
{
    if (n > out_cap) {
        uint8_t *p = xiz_alloc(out_buf, n);

        if (p == NULL) {
            return NULL;
        }
        out_buf = p;
        out_cap = n;
    }
    return out_buf;
}

//-------------------------------------------------------------------------------------------------
// Function:    read_file
// Description: Read a whole file into a new buffer.
// Parameter:   const char *path                        file name
//              uint8_t **data                          receives the buffer (free with free())
//              size_t *size                            receives the size in bytes
// Return:      int                                     0 on success, -1 on error (reported)
//-------------------------------------------------------------------------------------------------
static int read_file(const char *path, uint8_t **data, size_t *size)
{
    FILE *fp = fopen(path, "rb");
    uint8_t *buf = NULL;
    size_t cap = 0;
    size_t len = 0;

    if (fp == NULL) {
        fprintf(stderr, "xiz: can't open '%s' - %s\n", path, sys_reason());
        return -1;
    }
    // Read in steps until the end: the Q9 C library cannot seek to the end to learn the size.
    for (;;) {
        size_t n;

        if (len == cap) {
            uint8_t *p = xiz_alloc(buf, cap + XIZ_READ_STEP);

            if (p == NULL) {
                fprintf(stderr, "xiz: '%s' does not fit into memory\n", path);
                xiz_release(buf);
                fclose(fp);
                return -1;
            }
            buf = p;
            cap += XIZ_READ_STEP;
        }
        n = fread(buf + len, 1, cap - len, fp);
        if (n == 0) {
            break;
        }
        len += n;
    }
    fclose(fp);
    *data = buf;
    *size = len;
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    entry_at
// Description: Address of directory record i. The address is computed in bytes because the Q9
//              compiler scales "pointer to struct + n" by 4 instead of the size of the struct.
// Parameter:   const xiz_archive *ar                   archive
//              uint32_t i                              record number
// Return:      xiz_entry *                             the record
//-------------------------------------------------------------------------------------------------
static xiz_entry *entry_at(const xiz_archive *ar, uint32_t i)
{
    return (xiz_entry *)(void *)((char *)ar->entry + (size_t)i * sizeof(xiz_entry));
}

//-------------------------------------------------------------------------------------------------
// Function:    archive_open
// Description: Read an archive and its directory. Folder records set the folder of the files
//              that follow; every file gets the offset of its packed data.
// Parameter:   const char *path                        archive file name
//              xiz_archive *ar                         receives the archive
// Return:      int                                     0 on success, -1 on error (reported)
//-------------------------------------------------------------------------------------------------
static int archive_open(const char *path, xiz_archive *ar)
{
    uint32_t hdrsize;
    uint32_t dirsize;
    size_t p;
    size_t end;
    size_t data_pos;
    const char *folder = "";
    uint32_t i;

    memset(ar, 0, sizeof(*ar));
    ar->path = path;
    if (read_file(path, &ar->data, &ar->size) != 0) {
        return -1;
    }
    if (ar->size < XIZ_HDR_SIZE) {
        fprintf(stderr, "xiz: '%s' is too short for an archive\n", path);
        return -1;
    }
    ar->version = le32(ar->data + XIZ_OFS_VERSION);
    ar->count = le32(ar->data + XIZ_OFS_COUNT);
    hdrsize = le32(ar->data + XIZ_OFS_HDRSIZE);
    dirsize = le32(ar->data + XIZ_OFS_DIRSIZE);
    if (ar->version != XIZ_VERSION || hdrsize != XIZ_HDR_SIZE) {
        fprintf(stderr, "xiz: '%s' is not an archive (version %lu, header size %lu)\n",
                path, (unsigned long)ar->version, (unsigned long)hdrsize);
        return -1;
    }
    if (dirsize > ar->size - XIZ_HDR_SIZE ||
        (size_t)ar->count > dirsize / (XIZ_REC_SIZE + 1u)) {
        fprintf(stderr, "xiz: '%s': directory does not fit into the file\n", path);
        return -1;
    }
    copy_text(ar->creator, ar->data + XIZ_OFS_CREATOR, XIZ_CREATOR_LEN);
    copy_text(ar->date, ar->data + XIZ_OFS_DATE, XIZ_DATE_LEN);

    ar->entry = xiz_alloc(NULL, ((size_t)ar->count + 1u) * sizeof(xiz_entry));
    if (ar->entry == NULL) {
        fprintf(stderr, "xiz: out of memory\n");
        return -1;
    }
    memset(ar->entry, 0, ((size_t)ar->count + 1u) * sizeof(xiz_entry));
    p = XIZ_HDR_SIZE;
    end = XIZ_HDR_SIZE + (size_t)dirsize;
    data_pos = end;
    for (i = 0; i < ar->count; i++) {
        xiz_entry *e = entry_at(ar, i);
        const uint8_t *name = ar->data + p;
        const uint8_t *nul = memchr(name, 0, end - p);
        size_t len = 0;

        if (nul != NULL) {
            len = (size_t)(nul - name);
        }
        if (nul == NULL || len > XIZ_NAME_MAX || end - p - len - 1u < XIZ_REC_SIZE) {
            fprintf(stderr, "xiz: '%s': directory record %lu is damaged\n", path,
                    (unsigned long)i + 1ul);
            return -1;
        }
        memcpy(e->name, name, len);
        e->name[len] = '\0';
        p += len + 1u;
        e->size = le32(ar->data + p);
        e->attr = le32(ar->data + p + 4u);
        e->date = le32(ar->data + p + 8u);
        e->time = le32(ar->data + p + 12u);
        e->kind = le32(ar->data + p + 16u);
        e->packed = le32(ar->data + p + 20u);
        p += XIZ_REC_SIZE;
        if ((e->attr & XIZ_ATTR_FOLDER) != 0) {
            folder = e->name;
            continue;
        }
        strcpy(e->folder, folder);
        if (e->packed > ar->size - data_pos) {
            fprintf(stderr, "xiz: '%s': data of '%s' runs past the end of the file\n",
                    path, e->name);
            return -1;
        }
        e->offset = data_pos;
        data_pos += e->packed;
    }
    if (p != end) {
        fprintf(stderr, "xiz: '%s': warning: %lu unused bytes in the directory\n", path,
                (unsigned long)(end - p));
    }
    if (data_pos != ar->size) {
        fprintf(stderr, "xiz: '%s': warning: %lu bytes after the last entry\n", path,
                (unsigned long)(ar->size - data_pos));
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    archive_close
// Description: Free the memory of an archive.
// Parameter:   xiz_archive *ar                         archive
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void archive_close(xiz_archive *ar)
{
    xiz_release(ar->entry);
    xiz_release(ar->data);
    ar->entry = NULL;
    ar->data = NULL;
}

//-------------------------------------------------------------------------------------------------
// Function:    is_folder
// Description: Tell whether a directory record is a folder.
// Parameter:   const xiz_entry *e                      directory record
// Return:      int                                     1 for a folder, 0 for a file
//-------------------------------------------------------------------------------------------------
static int is_folder(const xiz_entry *e)
{
    return (e->attr & XIZ_ATTR_FOLDER) != 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    entry_path
// Description: Build the path of an entry inside the archive: folder/name or name. Names are
//              at most XIZ_NAME_MAX long, so XIZ_PATH_MAX always suffices.
// Parameter:   const xiz_entry *e                      directory record
//              char *buf                               receives the path, XIZ_PATH_MAX bytes
// Return:      const char *                            buf
//-------------------------------------------------------------------------------------------------
static const char *entry_path(const xiz_entry *e, char *buf)
{
    join_path(buf, XIZ_PATH_MAX, e->folder, e->name);
    return buf;
}

//-------------------------------------------------------------------------------------------------
// Function:    method_name
// Description: Name the packing method of a file from the first bytes of its data.
// Parameter:   const xiz_archive *ar                   archive
//              const xiz_entry *e                      file record
// Return:      const char *                            "lzw", "deflate", "stored" or "?"
//-------------------------------------------------------------------------------------------------
static const char *method_name(const xiz_archive *ar, const xiz_entry *e)
{
    const uint8_t *src = ar->data + e->offset;

    if (e->packed >= 2u && src[0] == LZW_SIG0 && src[1] == LZW_SIG1) {
        return "lzw";
    }
    if (e->packed >= 2u && src[0] == GZ_SIG0 && src[1] == GZ_SIG1) {
        return "deflate";
    }
    if (e->packed == e->size) {
        return "stored";
    }
    return "?";
}

//-------------------------------------------------------------------------------------------------
// Function:    crc32_of
// Description: CRC-32 as used by gzip.
// Parameter:   const uint8_t *p                        data
//              size_t n                                number of bytes
// Return:      uint32_t                                checksum
//-------------------------------------------------------------------------------------------------
static uint32_t crc32_of(const uint8_t *p, size_t n)
{
    uint32_t crc = CRC32_INIT;
    unsigned k;

    while (n > 0) {
        crc ^= *p;
        p++;
        n--;
        for (k = 0; k < 8u; k++) {
            if ((crc & 1u) != 0) {
                crc = (crc >> 1) ^ CRC32_POLY;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc ^ CRC32_INIT;
}

//-------------------------------------------------------------------------------------------------
// Function:    lzw_code
// Description: Read one LZW code; codes are packed lowest bit first.
// Parameter:   const uint8_t *src                      code data
//              size_t pos                              bit position of the code
//              unsigned n                              code width in bits
// Return:      uint32_t                                the code
//-------------------------------------------------------------------------------------------------
static uint32_t lzw_code(const uint8_t *src, size_t pos, unsigned n)
{
    uint32_t v = 0;
    unsigned i;

    for (i = 0; i < n; i++) {
        size_t bit = pos + i;
        uint32_t b = (uint32_t)((src[bit >> 3] >> (bit & 7u)) & 1u);

        v |= b << i;
    }
    return v;
}

//-------------------------------------------------------------------------------------------------
// Function:    lzw_align
// Description: The writer emits codes in groups of eight; when the code width changes, the
//              rest of the current group is padding. Skip to the end of the group.
// Parameter:   size_t pos                              current bit position
//              size_t base                             bit position where the group count began
//              unsigned bits                           code width of the group
// Return:      size_t                                  bit position after the padding
//-------------------------------------------------------------------------------------------------
static size_t lzw_align(size_t pos, size_t base, unsigned bits)
{
    size_t group = (size_t)bits * 8u;

    return base + ((pos - base + group - 1u) / group) * group;
}

//-------------------------------------------------------------------------------------------------
// Function:    lzw_decode
// Description: Unpack LZW code data (without the 3-byte header).
// Parameter:   const uint8_t *src                      code data
//              size_t len                              its length in bytes
//              unsigned maxbits                        largest code width
//              int block_mode                          1: code LZW_CLEAR empties the table
//              uint8_t *out                            output buffer
//              size_t outsize                          size of the output buffer
//              size_t *produced                        receives the number of bytes unpacked
// Return:      const char *                            NULL on success, else the reason
//-------------------------------------------------------------------------------------------------
static const char *lzw_decode(const uint8_t *src, size_t len, unsigned maxbits, int block_mode,
                              uint8_t *out, size_t outsize, size_t *produced)
{
    uint16_t *prefix;
    uint8_t *suffix;
    uint8_t *stack;
    const char *why = NULL;
    size_t total = len * 8u;
    size_t pos = 0;
    size_t base = 0;
    size_t op = 0;
    unsigned bits = LZW_INIT_BITS;
    uint32_t maxmax = (uint32_t)1 << maxbits;
    uint32_t maxcode = ((uint32_t)1 << bits) - 1u;
    uint32_t free_ent = LZW_LITERALS;
    uint32_t oldcode = 0;
    int first = 1;
    uint8_t finchar = 0;

    if (block_mode) {
        free_ent = LZW_FIRST;
    }
    if (lzw_prefix == NULL) {
        lzw_prefix = xiz_alloc(NULL, (size_t)LZW_TABLE_SIZE * sizeof(uint16_t));
        lzw_suffix = xiz_alloc(NULL, (size_t)LZW_TABLE_SIZE);
        lzw_stack = xiz_alloc(NULL, (size_t)LZW_TABLE_SIZE);
    }
    prefix = lzw_prefix;
    suffix = lzw_suffix;
    stack = lzw_stack;
    if (prefix == NULL || suffix == NULL || stack == NULL) {
        why = "out of memory";
    }
    while (why == NULL) {
        uint32_t code;
        uint32_t incode;
        size_t sp = 0;

        if (free_ent > maxcode) {
            pos = lzw_align(pos, base, bits);
            base = pos;
            bits++;
            if (bits == maxbits) {
                maxcode = maxmax;
            } else {
                maxcode = ((uint32_t)1 << bits) - 1u;
            }
        }
        if (pos + bits > total) {
            break;
        }
        code = lzw_code(src, pos, bits);
        pos += bits;
        if (first) {
            if (code >= LZW_LITERALS) {
                why = "first LZW code is not a byte";
                break;
            }
            if (op >= outsize) {
                why = "more data than the directory says";
                break;
            }
            finchar = (uint8_t)code;
            out[op++] = finchar;
            oldcode = code;
            first = 0;
            continue;
        }
        if (block_mode && code == LZW_CLEAR) {
            // The next code adds an unused entry at LZW_CLEAR, as the writer does.
            free_ent = LZW_FIRST - 1u;
            pos = lzw_align(pos, base, bits);
            base = pos;
            bits = LZW_INIT_BITS;
            maxcode = ((uint32_t)1 << bits) - 1u;
            continue;
        }
        incode = code;
        if (code >= free_ent) {
            if (code > free_ent) {
                why = "bad LZW code";
                break;
            }
            stack[sp++] = finchar;
            code = oldcode;
        }
        while (code >= LZW_LITERALS && sp < LZW_TABLE_SIZE) {
            stack[sp++] = suffix[code];
            code = prefix[code];
        }
        if (sp >= LZW_TABLE_SIZE) {
            why = "bad LZW table";
            break;
        }
        finchar = (uint8_t)code;
        stack[sp++] = finchar;
        if (sp > outsize - op) {
            why = "more data than the directory says";
            break;
        }
        while (sp > 0) {
            sp--;
            out[op++] = stack[sp];
        }
        if (free_ent < maxmax) {
            prefix[free_ent] = (uint16_t)oldcode;
            suffix[free_ent] = finchar;
            free_ent++;
        }
        oldcode = incode;
    }
    *produced = op;
    return why;
}

//-------------------------------------------------------------------------------------------------
// Function:    br_bits
// Description: Take n bits from the bit reader, lowest bit first.
// Parameter:   bit_reader *br                          bit reader
//              unsigned n                              number of bits, 0..16
// Return:      uint32_t                                the bits; bits past the end are 0 and
//                                                      set overrun
//-------------------------------------------------------------------------------------------------
static uint32_t br_bits(bit_reader *br, unsigned n)
{
    uint32_t v;

    while (br->cnt < n) {
        uint32_t byte = 0;

        if (br->pos < br->len) {
            byte = br->src[br->pos];
            br->pos++;
        } else {
            br->overrun = 1;
        }
        br->buf |= byte << br->cnt;
        br->cnt += 8u;
    }
    v = br->buf & (((uint32_t)1 << n) - 1u);
    br->buf >>= n;
    br->cnt -= n;
    return v;
}

//-------------------------------------------------------------------------------------------------
// Function:    huf_build
// Description: Build a canonical Huffman code from the code length of each symbol.
// Parameter:   huffman *h                              receives the code
//              const uint8_t *length                   code length per symbol, 0 = unused
//              unsigned n                              number of symbols
// Return:      int                                     0 on success, -1 if the lengths are
//                                                      over-subscribed
//-------------------------------------------------------------------------------------------------
static int huf_build(huffman *h, const uint8_t *length, unsigned n)
{
    uint16_t offs[HUF_MAX_BITS + 1];
    long left = 1;
    unsigned len;
    unsigned sym;

    memset(h->count, 0, sizeof(h->count));
    for (sym = 0; sym < n; sym++) {
        h->count[length[sym]]++;
    }
    for (len = 1; len <= HUF_MAX_BITS; len++) {
        left = left * 2 - (long)h->count[len];
        if (left < 0) {
            return -1;
        }
    }
    offs[1] = 0;
    for (len = 1; len < HUF_MAX_BITS; len++) {
        offs[len + 1] = (uint16_t)(offs[len] + h->count[len]);
    }
    for (sym = 0; sym < n; sym++) {
        if (length[sym] != 0) {
            h->symbol[offs[length[sym]]] = (uint16_t)sym;
            offs[length[sym]]++;
        }
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    huf_decode
// Description: Read one symbol: walk the code lengths, comparing the bits read so far with the
//              first code of each length.
// Parameter:   bit_reader *br                          bit reader
//              const huffman *h                        code
// Return:      int                                     symbol, or -1 for an unknown code
//-------------------------------------------------------------------------------------------------
static int huf_decode(bit_reader *br, const huffman *h)
{
    long code = 0;
    long first = 0;
    long index = 0;
    unsigned len;

    for (len = 1; len <= HUF_MAX_BITS; len++) {
        long count = (long)h->count[len];

        code |= (long)br_bits(br, 1);
        if (code - first < count) {
            return (int)h->symbol[index + code - first];
        }
        index += count;
        first = (first + count) * 2;
        code *= 2;
    }
    return -1;
}

//-------------------------------------------------------------------------------------------------
// Function:    inflate_codes
// Description: Unpack the symbols of one Huffman-coded deflate block.
// Parameter:   bit_reader *br                          bit reader
//              const huffman *lit                      literal/length code
//              const huffman *dist                     distance code
//              uint8_t *out                            output buffer
//              size_t outsize                          size of the output buffer
//              size_t *op                              output position, updated
// Return:      const char *                            NULL on success, else the reason
//-------------------------------------------------------------------------------------------------
static const char *inflate_codes(bit_reader *br, const huffman *lit, const huffman *dist,
                                 uint8_t *out, size_t outsize, size_t *op)
{
    for (;;) {
        int sym = huf_decode(br, lit);
        int ds;
        size_t length;
        size_t distance;

        if (br->overrun) {
            return "packed data ends too early";
        }
        if (sym < 0) {
            return "bad literal/length code";
        }
        if (sym < DEFLATE_LITERALS) {
            if (*op >= outsize) {
                return "more data than the directory says";
            }
            out[*op] = (uint8_t)sym;
            (*op)++;
            continue;
        }
        if (sym == DEFLATE_END_BLOCK) {
            return NULL;
        }
        sym -= DEFLATE_FIRST_LEN;
        if (sym >= (int)DEFLATE_NLEN) {
            return "bad length symbol";
        }
        length = (size_t)len_base[sym] + br_bits(br, len_extra[sym]);
        ds = huf_decode(br, dist);
        if (ds < 0 || ds >= (int)DEFLATE_NDIST) {
            return "bad distance code";
        }
        distance = (size_t)dist_base[ds] + br_bits(br, dist_extra[ds]);
        if (distance > *op) {
            return "distance points before the start";
        }
        if (length > outsize - *op) {
            return "more data than the directory says";
        }
        while (length > 0) {
            out[*op] = out[*op - distance];
            (*op)++;
            length--;
        }
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    inflate_dynamic
// Description: Read the Huffman codes at the start of a dynamic deflate block.
// Parameter:   bit_reader *br                          bit reader
//              huffman *lit                            receives the literal/length code
//              huffman *dist                           receives the distance code
// Return:      const char *                            NULL on success, else the reason
//-------------------------------------------------------------------------------------------------
static const char *inflate_dynamic(bit_reader *br, huffman *lit, huffman *dist)
{
    uint8_t length[DEFLATE_MAX_LIT + DEFLATE_NDIST];
    huffman clen;
    unsigned nlen = (unsigned)br_bits(br, 5) + DEFLATE_FIRST_LEN;
    unsigned ndist = (unsigned)br_bits(br, 5) + 1u;
    unsigned ncode = (unsigned)br_bits(br, 4) + 4u;
    unsigned idx;

    if (nlen > DEFLATE_MAX_LIT || ndist > DEFLATE_NDIST) {
        return "bad code counts";
    }
    memset(length, 0, sizeof(length));
    for (idx = 0; idx < DEFLATE_NCLEN; idx++) {
        if (idx < ncode) {
            length[clen_order[idx]] = (uint8_t)br_bits(br, 3);
        }
    }
    if (huf_build(&clen, length, DEFLATE_NCLEN) != 0) {
        return "bad code length code";
    }
    memset(length, 0, sizeof(length));
    idx = 0;
    while (idx < nlen + ndist) {
        int sym = huf_decode(br, &clen);
        unsigned rep;
        uint8_t val = 0;

        if (sym < 0 || br->overrun) {
            return "bad code length";
        }
        if (sym < DEFLATE_REP_PREV) {
            length[idx] = (uint8_t)sym;
            idx++;
            continue;
        }
        if (sym == DEFLATE_REP_PREV) {
            if (idx == 0) {
                return "repeat without a previous length";
            }
            val = length[idx - 1u];
            rep = 3u + (unsigned)br_bits(br, 2);
        } else if (sym == DEFLATE_REP_ZERO) {
            rep = 3u + (unsigned)br_bits(br, 3);
        } else {
            rep = 11u + (unsigned)br_bits(br, 7);
        }
        if (idx + rep > nlen + ndist) {
            return "code lengths run past the end";
        }
        while (rep > 0) {
            length[idx] = val;
            idx++;
            rep--;
        }
    }
    if (length[DEFLATE_END_BLOCK] == 0) {
        return "no end-of-block code";
    }
    if (huf_build(lit, length, nlen) != 0 || huf_build(dist, length + nlen, ndist) != 0) {
        return "bad Huffman code";
    }
    return NULL;
}

//-------------------------------------------------------------------------------------------------
// Function:    fixed_codes
// Description: Build the fixed Huffman codes of deflate (RFC 1951, section 3.2.6).
// Parameter:   huffman *lit                            receives the literal/length code
//              huffman *dist                           receives the distance code
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void fixed_codes(huffman *lit, huffman *dist)
{
    uint8_t length[DEFLATE_FIX_LIT];
    unsigned sym;

    for (sym = 0; sym < DEFLATE_FIX_LIT; sym++) {
        if (sym < 144u) {                       // literals 0..143: 8 bits
            length[sym] = 8;
        } else if (sym < 256u) {                // literals 144..255: 9 bits
            length[sym] = 9;
        } else if (sym < 280u) {                // end of block and lengths 257..279: 7 bits
            length[sym] = 7;
        } else {                                // lengths 280..287: 8 bits
            length[sym] = 8;
        }
    }
    huf_build(lit, length, DEFLATE_FIX_LIT);
    memset(length, 5, DEFLATE_NDIST);           // all distances: 5 bits
    huf_build(dist, length, DEFLATE_NDIST);
}

//-------------------------------------------------------------------------------------------------
// Function:    inflate_data
// Description: Unpack raw deflate data (stored, fixed and dynamic blocks).
// Parameter:   const uint8_t *src                      deflate data
//              size_t len                              its length in bytes
//              uint8_t *out                            output buffer
//              size_t outsize                          size of the output buffer
//              size_t *produced                        receives the number of bytes unpacked
// Return:      const char *                            NULL on success, else the reason
//-------------------------------------------------------------------------------------------------
static const char *inflate_data(const uint8_t *src, size_t len, uint8_t *out, size_t outsize,
                                size_t *produced)
{
    bit_reader br;
    huffman lit;
    huffman dist;
    const char *why = NULL;
    size_t op = 0;
    uint32_t last = 0;

    memset(&br, 0, sizeof(br));
    br.src = src;
    br.len = len;
    while (why == NULL && last == 0) {
        uint32_t type;

        last = br_bits(&br, 1);
        type = br_bits(&br, 2);
        if (type == DEFLATE_STORED) {
            uint32_t n;
            uint32_t check;

            br.buf = 0;                             // skip to the next byte
            br.cnt = 0;
            n = br_bits(&br, 16);
            check = br_bits(&br, 16);
            if ((n ^ check) != DEFLATE_STORED_CHK || n > br.len - br.pos) {
                why = "bad stored block";
            } else if (n > outsize - op) {
                why = "more data than the directory says";
            } else {
                memcpy(out + op, br.src + br.pos, (size_t)n);
                op += n;
                br.pos += n;
            }
        } else if (type == DEFLATE_FIXED) {
            fixed_codes(&lit, &dist);
            why = inflate_codes(&br, &lit, &dist, out, outsize, &op);
        } else if (type == DEFLATE_DYNAMIC) {
            why = inflate_dynamic(&br, &lit, &dist);
            if (why == NULL) {
                why = inflate_codes(&br, &lit, &dist, out, outsize, &op);
            }
        } else {
            why = "bad block type";
        }
        if (why == NULL && br.overrun) {
            why = "packed data ends too early";
        }
    }
    *produced = op;
    return why;
}

//-------------------------------------------------------------------------------------------------
// Function:    gzip_unpack
// Description: Unpack gzip data: skip the header, inflate, compare CRC-32 and size.
// Parameter:   const uint8_t *src                      gzip data
//              size_t len                              its length in bytes
//              uint8_t *out                            output buffer
//              size_t outsize                          size of the output buffer
//              size_t *produced                        receives the number of bytes unpacked
//              int *sum_ok                             receives 1 if CRC-32 and size match
// Return:      const char *                            NULL on success, else the reason
//-------------------------------------------------------------------------------------------------
static const char *gzip_unpack(const uint8_t *src, size_t len, uint8_t *out, size_t outsize,
                               size_t *produced, int *sum_ok)
{
    size_t p = GZ_HDR_SIZE;
    size_t end;
    unsigned flags;
    const char *why;

    *produced = 0;
    *sum_ok = 0;
    if (len < GZ_HDR_SIZE + GZ_TRAILER_SIZE || src[GZ_OFS_CM] != GZ_CM_DEFLATE) {
        return "not deflate data";
    }
    end = len - GZ_TRAILER_SIZE;
    flags = src[GZ_OFS_FLAGS];
    if ((flags & GZ_FEXTRA) != 0 && p + 2u <= end) {
        p += 2u + ((size_t)src[p] | ((size_t)src[p + 1u] << 8));
    }
    if ((flags & GZ_FNAME) != 0) {
        while (p < end && src[p] != 0) {
            p++;
        }
        p++;
    }
    if ((flags & GZ_FCOMMENT) != 0) {
        while (p < end && src[p] != 0) {
            p++;
        }
        p++;
    }
    if ((flags & GZ_FHCRC) != 0) {
        p += 2u;
    }
    if (p > end) {
        return "bad gzip header";
    }
    why = inflate_data(src + p, end - p, out, outsize, produced);
    if (why == NULL && crc32_of(out, *produced) == le32(src + end) &&
        (uint32_t)*produced == le32(src + end + 4u)) {
        *sum_ok = 1;
    }
    return why;
}

//-------------------------------------------------------------------------------------------------
// Function:    unpack_entry
// Description: Unpack one file of the archive into the output buffer.
// Parameter:   const xiz_archive *ar                   archive
//              const xiz_entry *e                      file record
//              uint8_t **out                           receives the output buffer; it is
//                                                      used again for the next file
//              const char **why                        receives the reason on UNPACK_FAIL
// Return:      int                                     UNPACK_OK, UNPACK_BADSUM or UNPACK_FAIL
//-------------------------------------------------------------------------------------------------
static int unpack_entry(const xiz_archive *ar, const xiz_entry *e, uint8_t **out,
                        const char **why)
{
    const uint8_t *src = ar->data + e->offset;
    const char *method = method_name(ar, e);
    uint8_t *buf = out_buffer(e->size > 0 ? (size_t)e->size : 1u);
    size_t produced = 0;
    int sum_ok = 1;

    *why = NULL;
    *out = NULL;
    if (buf == NULL) {
        *why = "out of memory";
        return UNPACK_FAIL;
    }
    if (strcmp(method, "lzw") == 0) {
        unsigned flags = 0;
        unsigned bits;

        if (e->packed >= LZW_HDR_SIZE) {
            flags = src[LZW_HDR_SIZE - 1u];
        }
        if (e->packed < LZW_HDR_SIZE) {
            *why = "LZW data too short";
        } else if (flags == 0) {
            // Old writers leave the flag byte 0: block mode, code width not stored.
            for (bits = LZW_MAX_BITS; bits >= LZW_INIT_BITS; bits--) {
                *why = lzw_decode(src + LZW_HDR_SIZE, e->packed - LZW_HDR_SIZE, bits, 1,
                                  buf, e->size, &produced);
                if (*why == NULL && produced == e->size) {
                    break;
                }
            }
        } else if ((flags & LZW_FLAG_BITS) < LZW_INIT_BITS ||
                   (flags & LZW_FLAG_BITS) > LZW_MAX_BITS) {
            *why = "unsupported LZW code width";
        } else {
            *why = lzw_decode(src + LZW_HDR_SIZE, e->packed - LZW_HDR_SIZE,
                              flags & LZW_FLAG_BITS, (flags & LZW_FLAG_BLOCK) != 0,
                              buf, e->size, &produced);
        }
    } else if (strcmp(method, "deflate") == 0) {
        *why = gzip_unpack(src, e->packed, buf, e->size, &produced, &sum_ok);
    } else if (strcmp(method, "stored") == 0) {
        memcpy(buf, src, (size_t)e->size);
        produced = e->size;
    } else {
        *why = "unknown packing method";
    }
    if (*why == NULL && produced != e->size) {
        *why = "unpacked size differs from the directory";
    }
    if (*why != NULL) {
        return UNPACK_FAIL;
    }
    *out = buf;
    if (sum_ok) {
        return UNPACK_OK;
    }
    return UNPACK_BADSUM;
}

//-------------------------------------------------------------------------------------------------
// Function:    safe_name
// Description: Check that an entry or folder name can be used as one path component: not
//              empty, not "." or "..", no path separators.
// Parameter:   const char *name                        name
// Return:      int                                     1 if safe, 0 if not
//-------------------------------------------------------------------------------------------------
static int safe_name(const char *name)
{
    return name[0] != '\0' && strcmp(name, ".") != 0 && strcmp(name, "..") != 0 &&
           strpbrk(name, "/\\:") == NULL;
}

//-------------------------------------------------------------------------------------------------
// Function:    make_dir
// Description: Create a directory; an existing one is fine.
// Parameter:   const char *path                        directory path
// Return:      int                                     0 on success, -1 on error (reported)
//-------------------------------------------------------------------------------------------------
static int make_dir(const char *path)
{
#if defined(_OSK)
    int err = _xiz_makdir(path);

    if (err == 0 || err == Q9_ERR_CEF) {
        return 0;
    }
    {
        char num[XIZ_NUM_MAX * 2];

        num[0] = '\0';
        add_num(num, (unsigned long)(err >> 8), 10, 3, '0');
        add_text(num, ":", 0);
        add_num(num, (unsigned long)(err & 0xFF), 10, 3, '0');
        fprintf(stderr, "xiz: can't create directory '%s' - Error #%s\n", path, num);
    }
    return -1;
#else
#if defined(_WIN32)
    int r = _mkdir(path);
#else
    int r = mkdir(path, XIZ_DIR_MODE);
#endif

    if (r == 0 || errno == EEXIST) {
        return 0;
    }
    fprintf(stderr, "xiz: can't create directory '%s' - %s\n", path, strerror(errno));
    return -1;
#endif
}

//-------------------------------------------------------------------------------------------------
// Function:    make_dirs
// Description: Create a directory and all missing directories above it.
// Parameter:   const char *path                        directory path
// Return:      int                                     0 on success, -1 on error (reported)
//-------------------------------------------------------------------------------------------------
static int make_dirs(const char *path)
{
    char buf[XIZ_PATH_MAX];
    size_t i;

    if (strlen(path) >= sizeof(buf)) {
        fprintf(stderr, "xiz: path '%s' is too long\n", path);
        return -1;
    }
    strcpy(buf, path);
    for (i = 1; buf[i] != '\0'; i++) {
        if (buf[i] == '/') {
            buf[i] = '\0';
            if (make_dir(buf) != 0) {
                return -1;
            }
            buf[i] = '/';
        }
    }
    return make_dir(buf);
}

//-------------------------------------------------------------------------------------------------
// Function:    file_exists
// Description: Tell whether a file can be opened for reading.
// Parameter:   const char *path                        file path
// Return:      int                                     1 if it exists, 0 if not
//-------------------------------------------------------------------------------------------------
static int file_exists(const char *path)
{
    FILE *fp = fopen(path, "rb");

    if (fp == NULL) {
        return 0;
    }
    fclose(fp);
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    write_file
// Description: Write a buffer to a new file; an existing file is only replaced if allowed.
// Parameter:   const char *path                        file path
//              const uint8_t *data                     data
//              size_t len                              number of bytes
//              int overwrite                           1: replace an existing file
// Return:      int                                     0 on success, -1 on error (reported)
//-------------------------------------------------------------------------------------------------
static int write_file(const char *path, const uint8_t *data, size_t len, int overwrite)
{
    FILE *fp;

    if (!overwrite && file_exists(path)) {
        fprintf(stderr, "xiz: '%s' exists (-o replaces it)\n", path);
        return -1;
    }
    fp = fopen(path, "wb");
    if (fp == NULL) {
        fprintf(stderr, "xiz: can't create '%s' - %s\n", path, sys_reason());
        return -1;
    }
    if (fwrite(data, 1, len, fp) != len) {
        fprintf(stderr, "xiz: can't write '%s'\n", path);
        fclose(fp);
        return -1;
    }
    if (fclose(fp) != 0) {
        fprintf(stderr, "xiz: can't write '%s'\n", path);
        return -1;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    list_archive
// Description: Print the header and the directory of an archive.
// Parameter:   const xiz_archive *ar                   archive
// Return:      int                                     XIZ_EXIT_OK
//-------------------------------------------------------------------------------------------------
static int list_archive(const xiz_archive *ar)
{
    char path[XIZ_PATH_MAX];
    char line[XIZ_LINE_MAX];
    uint32_t i;

    printf("%s: version %lu, %lu entries, %s, \"%s\"\n", ar->path, (unsigned long)ar->version,
           (unsigned long)ar->count, ar->date, ar->creator);
    printf("    Size   Packed  Method   Date        Time   Attr      Name\n");
    for (i = 0; i < ar->count; i++) {
        const xiz_entry *e = entry_at(ar, i);

        line[0] = '\0';
        if (is_folder(e)) {
            add_text(line, "       -        -  folder   -           -      ", 0);
            add_num(line, (unsigned long)e->attr, 16, 8, '0');
            add_text(line, "  ", 0);
            add_text(line, e->name, 0);
            add_text(line, "/", 0);
        } else {
            add_num(line, (unsigned long)e->size, 10, 8, ' ');
            add_text(line, " ", 0);
            add_num(line, (unsigned long)e->packed, 10, 8, ' ');
            add_text(line, "  ", 0);
            add_text(line, method_name(ar, e), 7);
            add_text(line, "  ", 0);
            add_num(line, (unsigned long)(e->date >> 16), 10, 4, '0');
            add_text(line, "-", 0);
            add_num(line, (unsigned long)((e->date >> 8) & 0xFFu), 10, 2, '0');
            add_text(line, "-", 0);
            add_num(line, (unsigned long)(e->date & 0xFFu), 10, 2, '0');
            add_text(line, "  ", 0);
            add_num(line, (unsigned long)((e->time >> 8) & 0xFFu), 10, 2, '0');
            add_text(line, ":", 0);
            add_num(line, (unsigned long)(e->time & 0xFFu), 10, 2, '0');
            add_text(line, "  ", 0);
            add_num(line, (unsigned long)e->attr, 16, 8, '0');
            add_text(line, "  ", 0);
            add_text(line, entry_path(e, path), 0);
        }
        printf("%s\n", line);
    }
    return XIZ_EXIT_OK;
}

//-------------------------------------------------------------------------------------------------
// Function:    test_archive
// Description: Unpack every file in memory and report size and checksum.
// Parameter:   const xiz_archive *ar                   archive
// Return:      int                                     XIZ_EXIT_OK or XIZ_EXIT_FAIL
//-------------------------------------------------------------------------------------------------
static int test_archive(const xiz_archive *ar)
{
    char path[XIZ_PATH_MAX];
    unsigned long ok = 0;
    unsigned long badsum = 0;
    unsigned long failed = 0;
    uint32_t i;

    for (i = 0; i < ar->count; i++) {
        const xiz_entry *e = entry_at(ar, i);
        uint8_t *buf;
        const char *why;
        int r;

        if (is_folder(e)) {
            continue;
        }
        r = unpack_entry(ar, e, &buf, &why);
        entry_path(e, path);
        if (r == UNPACK_OK) {
            ok++;
        } else if (r == UNPACK_BADSUM) {
            badsum++;
            printf("  checksum wrong  %s\n", path);
        } else {
            failed++;
            printf("  failed          %s: %s\n", path, why);
        }
    }
    printf("%s: %lu files ok, %lu with a wrong checksum, %lu failed\n", ar->path, ok,
           badsum, failed);
    if (badsum == 0 && failed == 0) {
        return XIZ_EXIT_OK;
    }
    return XIZ_EXIT_FAIL;
}

//-------------------------------------------------------------------------------------------------
// Function:    extract_archive
// Description: Unpack every file below a directory, one subdirectory per archive folder.
//              Files with a wrong checksum are written, but reported.
// Parameter:   const xiz_archive *ar                   archive
//              const char *dir                         target directory
//              int overwrite                           1: replace existing files
// Return:      int                                     XIZ_EXIT_OK or XIZ_EXIT_FAIL
//-------------------------------------------------------------------------------------------------
static int extract_archive(const xiz_archive *ar, const char *dir, int overwrite)
{
    char path[XIZ_PATH_MAX];
    char name[XIZ_PATH_MAX];
    char sub[XIZ_PATH_MAX];
    int status = XIZ_EXIT_OK;
    uint32_t i;

    if (make_dirs(dir) != 0) {
        return XIZ_EXIT_FAIL;
    }
    for (i = 0; i < ar->count; i++) {
        const xiz_entry *e = entry_at(ar, i);
        uint8_t *buf;
        const char *why;
        int r;

        if (is_folder(e)) {
            continue;
        }
        entry_path(e, name);
        if (!safe_name(e->name) || (e->folder[0] != '\0' && !safe_name(e->folder))) {
            fprintf(stderr, "xiz: '%s': unsafe name '%s', not unpacked\n", ar->path, name);
            status = XIZ_EXIT_FAIL;
            continue;
        }
        if (join_path(path, sizeof(path), dir, name) != 0) {
            fprintf(stderr, "xiz: '%s': path for '%s' is too long\n", ar->path, name);
            status = XIZ_EXIT_FAIL;
            continue;
        }
        if (e->folder[0] != '\0') {
            join_path(sub, sizeof(sub), dir, e->folder);
            if (make_dir(sub) != 0) {
                status = XIZ_EXIT_FAIL;
                continue;
            }
        }
        r = unpack_entry(ar, e, &buf, &why);
        if (r == UNPACK_FAIL) {
            fprintf(stderr, "xiz: '%s': can't unpack '%s' - %s\n", ar->path, name, why);
            status = XIZ_EXIT_FAIL;
            continue;
        }
        if (write_file(path, buf, (size_t)e->size, overwrite) != 0) {
            status = XIZ_EXIT_FAIL;
        } else if (r == UNPACK_BADSUM) {
            printf("  unpacked  %s (checksum wrong)\n", path);
            status = XIZ_EXIT_FAIL;
        } else {
            printf("  unpacked  %s\n", path);
        }
    }
    return status;
}

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    xiz [<opts>] <archive.xiz>...\n", stdout);
    fputs("Purpose:  list, test or unpack help picture archives\n", stdout);
    fputs("     -l        list the entries (default)\n", stdout);
    fputs("     -t        test: unpack every file in memory, check size and checksum\n",
          stdout);
    fputs("     -x        unpack all files, one subdirectory per archive folder\n", stdout);
    fputs("     -d=<dir>  unpack below <dir> instead of the current directory\n", stdout);
    fputs("     -o        replace existing files when unpacking\n", stdout);
    fputs("     -?        show this text\n", stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Read the options, then list, test or unpack each archive named.
// Parameter:   int argc                                number of arguments
//              char **argv                             arguments
// Return:      int                                     exit status XIZ_EXIT_*
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    int cmd = CMD_LIST;
    const char *dir = ".";
    int overwrite = 0;
    int status = XIZ_EXIT_OK;
    int archives = 0;
    int i;

    for (i = 1; i < argc; i++) {
        const char *arg = argv[i];

        if (arg[0] != '-') {
            archives++;
        } else if (strcmp(arg, "-l") == 0) {
            cmd = CMD_LIST;
        } else if (strcmp(arg, "-t") == 0) {
            cmd = CMD_TEST;
        } else if (strcmp(arg, "-x") == 0) {
            cmd = CMD_EXTRACT;
        } else if (strcmp(arg, "-o") == 0) {
            overwrite = 1;
        } else if (strncmp(arg, "-d=", 3) == 0 && arg[3] != '\0') {
            dir = arg + 3;
        } else if (strcmp(arg, "-?") == 0) {
            usage();
            return XIZ_EXIT_OK;
        } else {
            fprintf(stderr, "xiz: unrecognized option '%s'\n", arg);
            usage();
            return XIZ_EXIT_USAGE;
        }
    }
    if (archives == 0) {
        usage();
        return XIZ_EXIT_USAGE;
    }
    for (i = 1; i < argc; i++) {
        xiz_archive ar;
        int r;

        if (argv[i][0] == '-') {
            continue;
        }
        if (archive_open(argv[i], &ar) != 0) {
            archive_close(&ar);
            status = XIZ_EXIT_FAIL;
            continue;
        }
        if (cmd == CMD_TEST) {
            r = test_archive(&ar);
        } else if (cmd == CMD_EXTRACT) {
            r = extract_archive(&ar, dir, overwrite);
        } else {
            r = list_archive(&ar);
        }
        if (r != XIZ_EXIT_OK) {
            status = r;
        }
        archive_close(&ar);
    }
    return status;
}
