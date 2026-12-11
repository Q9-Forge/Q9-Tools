//-------------------------------------------------------------------------------------------------
// File:        mbr.c
//
// Description: Show the MBR partitions and FAT/RBF boot sectors of a disk or image and create
//              matching PCF/RBF device descriptors from descriptor templates.
// Owner:       afoe / cla
// Version:     0.20
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-08-01| 0.10| Initial version                                                          | cla
// 26-11-25| 0.11| File and function headers, comments in English                           | cla
// 26-12-06| 0.20| RBF found on hard disks (no upper limit for sectors per track, sector     | cla
//         |     | size 0 = 256), messages in English, named offsets, fixed-width types      |
//---------+-----+--------------------------------------------------------------------------+------

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define SECTOR_SIZE       512           // bytes read per sector (MBR, boot sectors, LSN 0)
#define MODULE_MAX        256           // largest descriptor template in bytes
#define MODULE_MIN        51            // smallest template: header plus name and CRC
#define CRC_SIZE          3             // bytes of the module CRC at the end of a module
#define NAME_MAX_LEN      31            // longest descriptor name written into a template
#define FM_NAME_SIZE      16            // buffer for the file manager name of a template
#define DEVICE_NAME_SIZE  8             // buffer for a device name d0..d3
#define BYTE_MASK         0xFF          // low byte of a value
#define WORD_MASK         0xFFFF        // low word of a value
#define ASCII_MASK        0x7F          // strip bit 7 from a name character
#define LAST_CHAR         0x80          // bit 7: last character of a name
#define CRC_TOP_BIT       0x80          // CRC: feedback bit of the high byte
#define CRC_POLY_LOW      0x21          // CRC: polynomial bits that fall into the low byte
#define PRINTABLE_FIRST   0x20          // first printable character
#define PRINTABLE_END     0x7F          // first character after the printable range

// Exit codes of main.
#define EXIT_OK           0             // layout shown
#define EXIT_ERROR        1             // device or image not readable
#define EXIT_USAGE        2             // wrong command line
#define EXIT_UNKNOWN      3             // no known layout found
#define EXIT_GPT          4             // GUID partition table (not supported)

// Master boot record.
#define MBR_PART_OFFSET   446           // first entry of the partition table
#define MBR_PART_COUNT    4             // entries in the partition table
#define MBR_PART_SIZE     16            // bytes per entry
#define PART_BOOT         0             // entry: boot flag
#define PART_TYPE         4             // entry: partition type
#define PART_START        8             // entry: first sector (32 bit little-endian)
#define PART_COUNT        12            // entry: number of sectors (32 bit little-endian)
#define PART_ACTIVE       0x80          // boot flag of the active partition
#define SIGNATURE_OFFSET  510           // boot signature 55 AA
#define SIGNATURE_FIRST   0x55          // first byte of the boot signature
#define SIGNATURE_SECOND  0xAA          // second byte of the boot signature
#define GPT_LSN           1             // sector of the GPT header
#define GPT_SIGNATURE     "EFI PART"    // signature of the GPT header
#define GPT_SIGNATURE_LEN 8             // length of the GPT signature

// FAT boot sector (BIOS parameter block, little-endian).
#define BPB_BYTES         11            // bytes per sector (16 bit)
#define BPB_SPC           13            // sectors per cluster (8 bit)
#define BPB_RESERVED      14            // reserved sectors (16 bit)
#define BPB_FATS          16            // number of FATs (8 bit)
#define BPB_ROOT          17            // root directory entries (16 bit)
#define BPB_TOTAL16       19            // total sectors, 0 if the 32-bit field is used
#define BPB_FAT_SECTORS   22            // sectors per FAT (16 bit)
#define BPB_HIDDEN        28            // hidden sectors before the partition (32 bit)
#define BPB_TOTAL32       32            // total sectors (32 bit)
#define FAT_DIR_ENTRY     32            // bytes per root directory entry
#define FAT_SPC_MAX       128           // largest sectors per cluster value
#define FAT12_CLUSTERS    4085          // FAT12 has fewer clusters than this
#define FAT16_CLUSTERS    65525         // FAT16 has fewer clusters than this

// RBF identification sector (LSN 0, big-endian).
#define RBF_TOTAL         0             // total sectors (24 bit)
#define RBF_TRACK_SECTORS 3             // sectors per track on track 0 (8 bit)
#define RBF_MAP_BYTES     4             // bytes in the allocation map (16 bit)
#define RBF_CLUSTER       6             // sectors per allocation bit (16 bit)
#define RBF_ROOT          8             // sector of the root directory (24 bit)
#define RBF_SPT           17            // sectors per track (16 bit)
#define RBF_NAME          31            // volume name (32 bytes, bit 7 ends the name)
#define RBF_NAME_SIZE     32            // bytes of the volume name
#define RBF_LSN_SIZE      104           // logical sector size (16 bit, 0 = 256)
#define RBF_LSN_DEFAULT   256           // sector size of a volume that leaves the field 0
#define RBF_LSN_LARGE     512           // the other sector size RBF knows

// Q9 module header and device descriptor (big-endian offsets into the module).
#define MOD_SYNC_HIGH     0x4A          // first byte of the module sync word
#define MOD_SYNC_LOW      0xFC          // second byte of the module sync word
#define MOD_SIZE          4             // module size (32 bit)
#define MOD_NAME          14            // offset of the module name (low word of the 32-bit field)
#define MOD_PARITY        0x2E          // header parity word; the header ends behind it
#define DESC_FMGR_NAME    0x38          // offset of the file manager name (16 bit)
#define DESC_DRIVE_TYPE   0x4B          // device type (hard disk bit)
#define DESC_DENSITY      0x4C          // recording density
#define DESC_CYLINDERS    0x4E          // number of cylinders (16 bit)
#define DESC_SIDES        0x50          // number of heads
#define DESC_SECT_TRACK   0x52          // sectors per track (16 bit)
#define DESC_SECT_TRACK0  0x54          // sectors per track on track 0 (16 bit)
#define DESC_SECT_SIZE    0x5C          // sector size (16 bit)
#define DESC_CONTROL      0x5E          // control word (16 bit)
#define DESC_LSN_OFFSET   0x68          // first sector of the partition (32 bit)
#define DESC_TOTAL_CYL    0x6C          // total cylinders (16 bit)
#define TYPE_HARD_DISK    0x80          // device type: hard disk
#define DENSITY_SINGLE    0x00          // density: single
#define HD_HEADS          255           // fixed geometry of RBF descriptors: heads
#define HD_SECTORS        63            // fixed geometry of RBF descriptors: sectors per track
#define CONTROL_NO_FORMAT 0x0001        // control: formatting disabled
#define CONTROL_MULTI     0x0002        // control: multi-sector I/O
#define CONTROL_AUTOSIZE  0x0008        // control: take the geometry from the medium (PCF)

#if defined(__Q9_XTENSA__) || defined(__Q9_X86__)
extern void *q9e_tool_storage(void);
#define module ((unsigned char *)q9e_tool_storage())
#else
static unsigned char module[MODULE_MAX];
#endif

//-------------------------------------------------------------------------------------------------
// Function:    u16le
// Description: Read an unsigned 16-bit little-endian value.
// Parameter:   const unsigned char *p                  pointer to the bytes
// Return:      uint32_t                                value
//-------------------------------------------------------------------------------------------------
static uint32_t u16le(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
}

//-------------------------------------------------------------------------------------------------
// Function:    u32le
// Description: Read an unsigned 32-bit little-endian value.
// Parameter:   const unsigned char *p                  pointer to the bytes
// Return:      uint32_t                                value
//-------------------------------------------------------------------------------------------------
static uint32_t u32le(const unsigned char *p)
{
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

//-------------------------------------------------------------------------------------------------
// Function:    u24be
// Description: Read an unsigned 24-bit big-endian value.
// Parameter:   const unsigned char *p                  pointer to the bytes
// Return:      uint32_t                                value
//-------------------------------------------------------------------------------------------------
static uint32_t u24be(const unsigned char *p)
{
    return ((uint32_t)p[0] << 16)
         | ((uint32_t)p[1] << 8)
         | (uint32_t)p[2];
}

//-------------------------------------------------------------------------------------------------
// Function:    u16be
// Description: Read an unsigned 16-bit big-endian value.
// Parameter:   const unsigned char *p                  pointer to the bytes
// Return:      uint32_t                                value
//-------------------------------------------------------------------------------------------------
static uint32_t u16be(const unsigned char *p)
{
    return ((uint32_t)p[0] << 8) | (uint32_t)p[1];
}

//-------------------------------------------------------------------------------------------------
// Function:    u32be
// Description: Read an unsigned 32-bit big-endian value.
// Parameter:   const unsigned char *p                  pointer to the bytes
// Return:      uint32_t                                value
//-------------------------------------------------------------------------------------------------
static uint32_t u32be(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24)
         | ((uint32_t)p[1] << 16)
         | ((uint32_t)p[2] << 8)
         | (uint32_t)p[3];
}

//-------------------------------------------------------------------------------------------------
// Function:    put16be
// Description: Store a 16-bit value big-endian.
// Parameter:   unsigned char *p                        destination
//              uint32_t v                              value
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void put16be(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v >> 8);
    p[1] = (unsigned char)v;
}

//-------------------------------------------------------------------------------------------------
// Function:    put32be
// Description: Store a 32-bit value big-endian.
// Parameter:   unsigned char *p                        destination
//              uint32_t v                              value
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void put32be(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v >> 24);
    p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8);
    p[3] = (unsigned char)v;
}

//-------------------------------------------------------------------------------------------------
// Function:    has_signature
// Description: Check the boot signature 55 AA at the end of a sector.
// Parameter:   const unsigned char *sector             sector (SECTOR_SIZE bytes)
// Return:      int                                     1 if present, else 0
//-------------------------------------------------------------------------------------------------
static int has_signature(const unsigned char *sector)
{
    return sector[SIGNATURE_OFFSET] == SIGNATURE_FIRST &&
           sector[SIGNATURE_OFFSET + 1] == SIGNATURE_SECOND;
}

//-------------------------------------------------------------------------------------------------
// Function:    module_string
// Description: Copy a NUL-terminated string out of the loaded module buffer.
// Parameter:   uint32_t offset                         offset of the string in module[]
//              char *out                               receives the string
//              unsigned int max                        size of out in bytes
// Return:      int                                     1 if the string ends inside the module
//-------------------------------------------------------------------------------------------------
static int module_string(uint32_t offset, char *out, unsigned int max)
{
    unsigned int i = 0;

    if (offset >= MODULE_MAX || max == 0) {
        return 0;
    }
    while (offset < MODULE_MAX && i + 1 < max && module[offset] != 0) {
        out[i++] = (char)(module[offset++] & ASCII_MASK);
    }
    out[i] = '\0';
    return offset < MODULE_MAX && module[offset] == 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    q9_crc
// Description: Compute the Q9 module CRC (24 bit, start value $FFFFFF) over a buffer.
// Parameter:   const unsigned char *data               data to check
//              uint32_t length                         number of bytes
//              unsigned char *out                      receives the 3 inverted CRC bytes
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void q9_crc(const unsigned char *data, uint32_t length, unsigned char *out)
{
    unsigned char crc[CRC_SIZE] = { BYTE_MASK, BYTE_MASK, BYTE_MASK };
    uint32_t i;

    for (i = 0; i < length; i++) {
        unsigned int a = (unsigned int)(data[i] ^ crc[0]);
        crc[0] = crc[1];
        crc[1] = crc[2];
        crc[1] ^= (unsigned char)(a >> 7);
        crc[2] = (unsigned char)(a << 1);
        crc[1] ^= (unsigned char)(a >> 2);
        crc[2] ^= (unsigned char)(a << 6);
        /* Keep the intermediate value wider here.  The 24-bit CRC algorithm
           truncates only after the three XOR/shift steps, not after each
           individual assignment. */
        a ^= a << 1;
        a ^= a << 2;
        a ^= a << 4;
        a &= BYTE_MASK;
        if (a & CRC_TOP_BIT) {
            crc[0] ^= CRC_TOP_BIT;
            crc[2] ^= CRC_POLY_LOW;
        }
    }
    out[0] = (unsigned char)(crc[0] ^ BYTE_MASK);
    out[1] = (unsigned char)(crc[1] ^ BYTE_MASK);
    out[2] = (unsigned char)(crc[2] ^ BYTE_MASK);
}

//-------------------------------------------------------------------------------------------------
// Function:    repair_module
// Description: Recompute the header parity and the CRC of the module in module[] after it was
//              changed.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void repair_module(void)
{
    uint32_t size = u32be(module + MOD_SIZE);
    uint32_t i;
    uint32_t parity = 0;
    unsigned char crc[CRC_SIZE];

    /* The parity word itself must not take part in its calculation. */
    for (i = 0; i < MOD_PARITY; i += 2) {
        parity ^= ((uint32_t)module[i] << 8) | module[i + 1];
    }
    put16be(module + MOD_PARITY, WORD_MASK ^ parity);
    q9_crc(module, size - CRC_SIZE, crc);
    module[size - 3] = crc[0];
    module[size - 2] = crc[1];
    module[size - 1] = crc[2];
}

//-------------------------------------------------------------------------------------------------
// Function:    load_module
// Description: Load a descriptor template into module[] and check sync word and size.
// Parameter:   FILE *f                                 open template file
//              uint32_t *size                          receives the module size in bytes
// Return:      int                                     1 on success, 0 on error
//-------------------------------------------------------------------------------------------------
static int load_module(FILE *f, uint32_t *size)
{
    long n;

    if (fseek(f, 0L, SEEK_END) != 0) return 0;
    n = ftell(f);
    if (n < MODULE_MIN || n > MODULE_MAX || fseek(f, 0L, SEEK_SET) != 0) return 0;
    if (fread(module, 1, (size_t)n, f) != (size_t)n) return 0;
    if (module[0] != MOD_SYNC_HIGH || module[1] != MOD_SYNC_LOW ||
        u32be(module + MOD_SIZE) != (uint32_t)n) return 0;
    *size = (uint32_t)n;
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    make_descriptor
// Description: Create a PCF or RBF device descriptor from a template: set the name,
//              geometry, LSN offset and sector size, recompute parity and CRC and write
//              the module to output_path.
// Parameter:   const char *template_path               descriptor template
//              const char *output_path                 output file
//              const char *name                        module name (d0..d3)
//              int want_pcf                            1 for PCF, 0 for RBF
//              uint32_t lsn                            first sector of the partition
//              uint32_t sectors                        partition size in sectors
//              uint32_t sector_size                    sector size in bytes
// Return:      int                                     1 on success, 0 on error
//-------------------------------------------------------------------------------------------------
static int make_descriptor(const char *template_path, const char *output_path,
                           const char *name, int want_pcf, uint32_t lsn,
                           uint32_t sectors, uint32_t sector_size)
{
    FILE *in, *out;
    uint32_t size = 0, name_off, fm_off, cylinders = 0;
    uint32_t control;
    char fm[FM_NAME_SIZE];

    in = fopen(template_path, "rb");
    if (!in || !load_module(in, &size)) {
        if (in) fclose(in);
        printf("  Descriptor: template '%s' not readable or not a Q9 module\n", template_path);
        return 0;
    }
    fclose(in);

    fm_off = u16be(module + DESC_FMGR_NAME);
    if (!module_string(fm_off, fm, sizeof(fm)) ||
        (want_pcf && strcmp(fm, "pcf") != 0) ||
        (!want_pcf && strcmp(fm, "rbf") != 0)) {
        printf("  Descriptor: template '%s' has the wrong file manager (%s)\n",
               template_path, fm);
        return 0;
    }

    /* The module name offset is the low word of the 32-bit field before it.  The high word
       spans the owner field, so reading the whole long would point at the module start and
       corrupt the header before the CRC is repaired. */
    name_off = u16be(module + MOD_NAME);
    if (name_off >= size || strlen(name) > NAME_MAX_LEN) return 0;
    /* Name field in the supplied descriptor templates is long enough for d0..d3. */
    strcpy((char *)(module + name_off), name);

    /* PCF can derive the real medium geometry from the FAT BPB at the
       partition offset.  Do not derive fixed CHS values from the partition
       length: the backing disk can contain trailing sectors outside the
       partition (the Q9 2-GB image does), which otherwise yields a bad type error.
       RBF descriptors still use the classic fixed geometry. */
    if (want_pcf) {
        module[DESC_DRIVE_TYPE] = TYPE_HARD_DISK;
        module[DESC_DENSITY] = DENSITY_SINGLE;
        put16be(module + DESC_CYLINDERS, 0);       /* auto-size */
        module[DESC_SIDES] = 0;
        put16be(module + DESC_SECT_TRACK, 0);
        put16be(module + DESC_SECT_TRACK0, 0);
    } else {
        cylinders = (sectors + (uint32_t)HD_HEADS * HD_SECTORS - 1U) / ((uint32_t)HD_HEADS * HD_SECTORS);
        if (cylinders == 0) cylinders = 1;
        if (cylinders > WORD_MASK) return 0;
        put16be(module + DESC_CYLINDERS, cylinders);
        module[DESC_SIDES] = HD_HEADS;
        put16be(module + DESC_SECT_TRACK, HD_SECTORS);
        put16be(module + DESC_SECT_TRACK0, HD_SECTORS);
    }
    if (sector_size > WORD_MASK) return 0;
    put16be(module + DESC_SECT_SIZE, sector_size);
    put16be(module + DESC_TOTAL_CYL, want_pcf ? 0 : cylinders);
    put32be(module + DESC_LSN_OFFSET, lsn);
    /* The file manager name ("pcf" or "rbf") follows the device fields in the template;
       it is not a total-byte field.  Do not overwrite it: the generated descriptor would
       load but fail later with a bad type error. */

    /* Format disabled + multi-sector I/O; preserve other template bits. */
    control = u16be(module + DESC_CONTROL);
    control |= CONTROL_NO_FORMAT | CONTROL_MULTI;
    if (want_pcf) control |= CONTROL_AUTOSIZE;
    put16be(module + DESC_CONTROL, control);
    repair_module();

    out = fopen(output_path, "wb");
    if (!out || fwrite(module, 1, (size_t)size, out) != (size_t)size) {
        if (out) fclose(out);
        return 0;
    }
    fclose(out);
    printf("  Descriptor created: %s (%s, LSN offset %u, %u bytes)\n",
           output_path, want_pcf ? "PCF" : "RBF", (unsigned int)lsn,
           (unsigned int)(sectors * sector_size));
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    known_partition_type
// Description: Check whether an MBR partition type byte is a known FAT/Linux/BSD/GPT type.
// Parameter:   unsigned char type                      partition type byte
// Return:      int                                     1 if known, else 0
//-------------------------------------------------------------------------------------------------
static int known_partition_type(unsigned char type)
{
    switch (type) {
    /* FAT12, FAT16 small/large, extended, FAT32 CHS/LBA, FAT16 LBA, extended LBA */
    case 0x01: case 0x04: case 0x05: case 0x06:
    case 0x0B: case 0x0C: case 0x0E: case 0x0F:
    /* the hidden variants of the FAT types above */
    case 0x11: case 0x14: case 0x16:
    case 0x1B: case 0x1C: case 0x1E:
    /* Linux swap, Linux, Linux extended, Linux LVM */
    case 0x82: case 0x83: case 0x85: case 0x8E:
    /* BSD, GPT protective MBR, EFI system partition */
    case 0xA5: case 0xEE: case 0xEF:
        return 1;
    default:
        return 0;
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    looks_like_mbr
// Description: Check whether a sector is a plausible MBR: signature 55 AA and at least
//              one entry with a known type, a start and a length.
// Parameter:   const unsigned char *sector             sector 0 (512 bytes)
// Return:      int                                     1 if plausible, else 0
//-------------------------------------------------------------------------------------------------
static int looks_like_mbr(const unsigned char *sector)
{
    int i;

    if (!has_signature(sector)) {
        return 0;
    }
    for (i = 0; i < MBR_PART_COUNT; i++) {
        const unsigned char *p = sector + MBR_PART_OFFSET + i * MBR_PART_SIZE;
        uint32_t start = u32le(p + PART_START);
        uint32_t count = u32le(p + PART_COUNT);
        if (known_partition_type(p[PART_TYPE]) && start != 0 && count != 0) {
            return 1;
        }
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    looks_like_fat
// Description: Check whether a sector is a plausible FAT16 boot sector with 512-byte sectors.
// Parameter:   const unsigned char *b                  boot sector (512 bytes)
// Return:      int                                     1 if plausible, else 0
//-------------------------------------------------------------------------------------------------
static int looks_like_fat(const unsigned char *b)
{
    uint32_t bytes = u16le(b + BPB_BYTES);
    uint32_t spc = b[BPB_SPC];
    uint32_t total = u16le(b + BPB_TOTAL16);
    uint32_t fatsz = u16le(b + BPB_FAT_SECTORS);
    uint32_t clusters;
    uint32_t root = u16le(b + BPB_ROOT);
    uint32_t root_sectors;

    if (!has_signature(b) || bytes != SECTOR_SIZE ||
        spc == 0 || spc > FAT_SPC_MAX || (spc & (spc - 1U)) != 0 ||
        b[BPB_FATS] == 0 || root == 0 || fatsz == 0) {
        return 0;
    }
    if (total == 0) {
        total = u32le(b + BPB_TOTAL32);
    }
    root_sectors = (root * FAT_DIR_ENTRY + bytes - 1U) / bytes;
    if (total <= 1U + (uint32_t)b[BPB_FATS] * fatsz + root_sectors) {
        return 0;
    }
    clusters = (total - 1U - (uint32_t)b[BPB_FATS] * fatsz - root_sectors) / spc;
    return clusters >= FAT12_CLUSTERS && clusters < FAT16_CLUSTERS;
}

//-------------------------------------------------------------------------------------------------
// Function:    rbf_sector_size
// Description: Return the logical sector size of an RBF identification sector; a volume that
//              leaves the field 0 uses 256-byte sectors.
// Parameter:   const unsigned char *b                  identification sector (LSN 0)
// Return:      uint32_t                                sector size in bytes
//-------------------------------------------------------------------------------------------------
static uint32_t rbf_sector_size(const unsigned char *b)
{
    uint32_t size = u16be(b + RBF_LSN_SIZE);

    return size == 0 ? RBF_LSN_DEFAULT : size;
}

//-------------------------------------------------------------------------------------------------
// Function:    looks_like_rbf
// Description: Check whether a sector is a plausible RBF identification sector (LSN 0). Hard
//              disks have large values for the sectors per track, so only a value of 0 is
//              refused there.
// Parameter:   const unsigned char *b                  sector (512 bytes)
// Return:      int                                     1 if plausible, else 0
//-------------------------------------------------------------------------------------------------
static int looks_like_rbf(const unsigned char *b)
{
    uint32_t total = u24be(b + RBF_TOTAL);
    uint32_t track_sectors = b[RBF_TRACK_SECTORS];
    uint32_t map_bytes = u16be(b + RBF_MAP_BYTES);
    uint32_t cluster = u16be(b + RBF_CLUSTER);
    uint32_t root_fd = u24be(b + RBF_ROOT);
    uint32_t spt = u16be(b + RBF_SPT);
    uint32_t lsn_size = rbf_sector_size(b);

    if (total == 0 || track_sectors == 0 || map_bytes == 0 ||
        cluster == 0 || root_fd == 0 || root_fd >= total || spt == 0 ||
        (lsn_size != RBF_LSN_DEFAULT && lsn_size != RBF_LSN_LARGE)) {
        return 0;
    }
    return 1;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_rbf_info
// Description: Print the main fields of an RBF identification sector found at LSN 0.
// Parameter:   const unsigned char *b                  identification sector
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_rbf_info(const unsigned char *b)
{
    char name[RBF_NAME_SIZE + 1];
    int i;

    /* Bit 7 marks the last character of the volume name; a NUL ends it as well. */
    for (i = 0; i < RBF_NAME_SIZE && b[RBF_NAME + i] != 0; i++) {
        unsigned char c = (unsigned char)(b[RBF_NAME + i] & ASCII_MASK);
        name[i] = (c >= PRINTABLE_FIRST && c < PRINTABLE_END) ? (char)c : '.';
        if (b[RBF_NAME + i] & LAST_CHAR) {
            i++;
            break;
        }
    }
    name[i] = '\0';

    printf("RBF at LSN 0 (no MBR)\n");
    printf("  Sectors: %u, track 0: %u, map bytes: %u, sectors per bit: %u\n",
           (unsigned int)u24be(b + RBF_TOTAL), (unsigned int)b[RBF_TRACK_SECTORS],
           (unsigned int)u16be(b + RBF_MAP_BYTES), (unsigned int)u16be(b + RBF_CLUSTER));
    printf("  Root directory: LSN %u, sectors per track: %u, sector size: %u, name: '%s'\n",
           (unsigned int)u24be(b + RBF_ROOT), (unsigned int)u16be(b + RBF_SPT),
           (unsigned int)rbf_sector_size(b), name);
    printf("  Descriptor: RBF, LSN offset 0, sector size %u, sectors %u\n",
           (unsigned int)rbf_sector_size(b), (unsigned int)u24be(b + RBF_TOTAL));
}

//-------------------------------------------------------------------------------------------------
// Function:    read_sector
// Description: Read one 512-byte sector of the device or image.
// Parameter:   FILE *f                                 open device or image
//              uint32_t lsn                            sector number
//              unsigned char *buf                      receives 512 bytes
// Return:      int                                     1 on success, 0 on error
//-------------------------------------------------------------------------------------------------
static int read_sector(FILE *f, uint32_t lsn, unsigned char *buf)
{
    long offset = (long)(lsn * (uint32_t)SECTOR_SIZE);

    if (fseek(f, offset, SEEK_SET) != 0) {
        return 0;
    }
    return fread(buf, 1, (size_t)SECTOR_SIZE, f) == (size_t)SECTOR_SIZE;
}

//-------------------------------------------------------------------------------------------------
// Function:    looks_like_gpt
// Description: Detect a GUID Partition Table by its signature at the start of LSN 1. The
//              protective MBR of a GPT disk often holds a type $EE entry that
//              known_partition_type() accepts, so this check must run before
//              looks_like_mbr(); otherwise the GPT header would be read as the boot
//              sector of a $EE partition.
// Parameter:   FILE *f                                 open device or image
// Return:      int                                     1 if GPT, else 0
//-------------------------------------------------------------------------------------------------
static int looks_like_gpt(FILE *f)
{
    unsigned char sector[SECTOR_SIZE];

    if (!read_sector(f, GPT_LSN, sector)) {
        return 0;
    }
    return memcmp(sector, GPT_SIGNATURE, GPT_SIGNATURE_LEN) == 0;
}

//-------------------------------------------------------------------------------------------------
// Function:    print_fat_info
// Description: Print the BPB fields of a FAT boot sector and the FAT type derived from them.
// Parameter:   const unsigned char *b                  boot sector (512 bytes)
//              uint32_t lsn                            sector number of the boot sector
//              uint32_t part_sectors                   partition size in sectors (0 if none)
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_fat_info(const unsigned char *b, uint32_t lsn, uint32_t part_sectors)
{
    uint32_t bytes, spc, reserved, fats, root_entries;
    uint32_t total, fat_sectors, hidden;
    uint32_t root_sectors, data_sectors, clusters;
    const char *kind = "unknown";

    if (!has_signature(b)) {
        printf("      Boot sector: no signature 55 AA\n");
        return;
    }

    bytes        = u16le(b + BPB_BYTES);
    spc          = b[BPB_SPC];
    reserved     = u16le(b + BPB_RESERVED);
    fats         = b[BPB_FATS];
    root_entries = u16le(b + BPB_ROOT);
    total        = u16le(b + BPB_TOTAL16);
    if (total == 0) {
        total = u32le(b + BPB_TOTAL32);
    }
    fat_sectors = u16le(b + BPB_FAT_SECTORS);
    hidden      = u32le(b + BPB_HIDDEN);

    if (bytes == 0 || spc == 0 || fats == 0) {
        printf("      Boot sector: incomplete BPB\n");
        return;
    }

    root_sectors = ((root_entries * FAT_DIR_ENTRY) + bytes - 1U) / bytes;
    if (total > reserved + fats * fat_sectors + root_sectors) {
        data_sectors = total - reserved - fats * fat_sectors - root_sectors;
        clusters = data_sectors / spc;
        if (clusters < FAT12_CLUSTERS) {
            kind = "FAT12";
        } else if (clusters < FAT16_CLUSTERS) {
            kind = "FAT16";
        } else {
            kind = "FAT32/too large";
        }
    } else {
        clusters = 0;
    }

    printf("      Boot sector LSN: %u, type: %s\n", (unsigned int)lsn, kind);
    printf("      Bytes per sector: %u, sectors per cluster: %u\n",
           (unsigned int)bytes, (unsigned int)spc);
    printf("      Total sectors (BPB): %u, partition: %u\n",
           (unsigned int)total, (unsigned int)part_sectors);
    printf("      Hidden/start: %u, reserved: %u, FATs: %u, ",
           (unsigned int)hidden, (unsigned int)reserved, (unsigned int)fats);
    printf("FAT sectors: %u\n", (unsigned int)fat_sectors);
    printf("      Data clusters: %u\n", (unsigned int)clusters);
    printf("      Descriptor: LSN offset %u, sector size %u\n",
           (unsigned int)lsn, (unsigned int)bytes);
}

//-------------------------------------------------------------------------------------------------
// Function:    print_partition
// Description: Print one MBR partition entry and the boot sector of the partition.
// Parameter:   FILE *f                                 open device or image
//              int number                              partition number 0..3
//              const unsigned char *p                  16-byte partition entry
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_partition(FILE *f, int number, const unsigned char *p)
{
    uint32_t start = u32le(p + PART_START);
    uint32_t count = u32le(p + PART_COUNT);
    uint32_t end;
    unsigned char boot = p[PART_BOOT];
    unsigned char type = p[PART_TYPE];
    unsigned char boot_sector[SECTOR_SIZE];

    if (type == 0 || count == 0) {
        printf("  Partition %d: empty\n", number);
        return;
    }

    end = start + count - 1U;
    printf("  Partition %d: type $%02X, %s, ", number, (unsigned int)type,
           boot == PART_ACTIVE ? "active" : "inactive");
    printf("start %u, end %u, sectors %u\n", (unsigned int)start, (unsigned int)end,
           (unsigned int)count);

    if (read_sector(f, start, boot_sector)) {
        print_fat_info(boot_sector, start, count);
    } else {
        printf("      Boot sector not readable\n");
    }
}

//-------------------------------------------------------------------------------------------------
// Function:    print_help
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void print_help(void)
{
    printf("Usage:   mbr <device-or-image> [<pcf-templ>] [<rbf-templ>]\n");
    printf("Purpose: find MBR, FAT and RBF partitions and create PCF/RBF\n");
    printf("         device descriptors for them\n");
    printf("Options:\n");
    printf("     <device-or-image>  device or image file to examine\n");
    printf("     <pcf-templ>        PCF descriptor template for FAT partitions found\n");
    printf("     <rbf-templ>        RBF descriptor template for RBF partitions found\n");
    printf("                        (without it, <pcf-templ> is used for them as well)\n");
    printf("     -?                 show this help\n");
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Read LSN 0 of the device or image and show its layout. GPT disks are only
//              reported (not supported). For a FAT or RBF file system directly at LSN 0, or
//              for each FAT/RBF partition of an MBR, a descriptor d0..d3 is created from the
//              template if one was given. Uses only ANSI C stdio, so it runs unchanged in
//              the emulator and on Q9 target hardware.
// Parameter:   int argc                                count of command line parameters
//              char **argv                             command line parameters
// Return:      int                                     0 ok, 1 error, 2 usage, 3 unknown, 4 GPT
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    FILE *f;
    unsigned char mbr[SECTOR_SIZE];
    const char *pcf_template = 0;
    const char *rbf_template = 0;
    char name[DEVICE_NAME_SIZE];
    int i;

    if (argc == 2 && strcmp(argv[1], "-?") == 0) {
        print_help();
        return EXIT_OK;
    }

    if (argc < 2 || argc > 4) {
        fprintf(stderr, "Usage: mbr <device-or-image> [<pcf-templ>] [<rbf-templ>]\n");
        fprintf(stderr, "       mbr -?   (help)\n");
        return EXIT_USAGE;
    }
    if (argc >= 3) pcf_template = argv[2];
    if (argc >= 4) rbf_template = argv[3];
    if (!rbf_template) rbf_template = pcf_template;

    f = fopen(argv[1], "rb");
    if (!f) {
        fprintf(stderr, "mbr: can't open '%s'\n", argv[1]);
        return EXIT_ERROR;
    }

    if (!read_sector(f, 0, mbr)) {
        fprintf(stderr, "mbr: can't read LSN 0 of '%s'\n", argv[1]);
        fclose(f);
        return EXIT_ERROR;
    }

    if (looks_like_gpt(f)) {
        printf("GPT (GUID partition table) found.\n");
        printf("This tool does not support GPT yet;\n");
        printf("use a disk or image with a classic MBR partition table.\n");
        fclose(f);
        return EXIT_GPT;
    }

    if (!looks_like_mbr(mbr)) {
        if (looks_like_fat(mbr)) {
            printf("FAT at LSN 0 (no MBR)\n");
            print_fat_info(mbr, 0, 0);
            if (pcf_template) {
                make_descriptor(pcf_template, "d0", "d0", 1,
                                0, u32le(mbr + BPB_TOTAL32), u16le(mbr + BPB_BYTES));
            }
            fclose(f);
            return EXIT_OK;
        }
        if (looks_like_rbf(mbr)) {
            print_rbf_info(mbr);
            if (rbf_template) {
                make_descriptor(rbf_template, "d0", "d0", 0,
                                0, u24be(mbr + RBF_TOTAL), rbf_sector_size(mbr));
            }
            fclose(f);
            return EXIT_OK;
        }
        printf("No plausible MBR, FAT or RBF layout found.\n");
        fclose(f);
        return EXIT_UNKNOWN;
    }

    printf("MBR: %s\n", argv[1]);
    printf("  Signature: 55 AA (valid), partition table plausible\n");
    for (i = 0; i < MBR_PART_COUNT; i++) {
        const unsigned char *p = mbr + MBR_PART_OFFSET + i * MBR_PART_SIZE;
        uint32_t start = u32le(p + PART_START);
        uint32_t count = u32le(p + PART_COUNT);
        unsigned char boot[SECTOR_SIZE];

        print_partition(f, i, p);
        if (p[PART_TYPE] != 0 && count != 0 && read_sector(f, start, boot)) {
            sprintf(name, "d%d", i);
            if (looks_like_fat(boot)) {
                if (pcf_template) {
                    make_descriptor(pcf_template, name, name, 1,
                                    start, count, u16le(boot + BPB_BYTES));
                }
            } else if (looks_like_rbf(boot)) {
                if (rbf_template) {
                    make_descriptor(rbf_template, name, name, 0,
                                    start, count, rbf_sector_size(boot));
                }
            }
        }
    }

    fclose(f);
    return EXIT_OK;
}
