/* Read-only OS-9 module inspection. No host structs, allocation or execution.
 * Reader returns zero on success. Offsets and lengths are bounded by extent.
 * ARM sync does not distinguish ARM32 from Q9 AArch64. */
#ifndef Q9_MODULE_IDENT_H
#define Q9_MODULE_IDENT_H
struct q9_ident_info {
    const char *format;
    unsigned long size, owner, exec, data, stack, crc;
    unsigned int header_size, revision, type_lang, attr_rev, edition, access;
    int little, compact, good_parity, good_crc;
    char name[64];
};
typedef int (*q9_ident_reader)(void *, unsigned long, void *, unsigned int);
static unsigned int q9_ident_u16(const unsigned char *p, int le)
{ return le ? p[0] | (unsigned int)p[1] << 8 : (unsigned int)p[0] << 8 | p[1]; }
static unsigned long q9_ident_u32(const unsigned char *p, int le)
{
    return le ? (unsigned long)p[0] | (unsigned long)p[1]<<8 | (unsigned long)p[2]<<16 | (unsigned long)p[3]<<24 :
        (unsigned long)p[0]<<24 | (unsigned long)p[1]<<16 | (unsigned long)p[2]<<8 | p[3];
}
/* Return 0 for a structurally valid module (integrity is reported separately),
 * -1 for an unrecognized sync, 1 for malformed/unsupported/truncated input.
 * Inspect the first module only; a file may contain concatenated modules. */
static int q9_ident_parse(q9_ident_reader read, void *ctx, unsigned long extent, struct q9_ident_info *m)
{
    unsigned char h[88], block[256], tail[3];
    unsigned long name, offset, crc = 0xffffffUL;
    unsigned int i, parity = 0, count;
    int le = 0, compact = 0;
    if (extent < 2 || read(ctx, 0, h, 2)) return 1;
    if (h[0] == 0x87 && h[1] == 0xcd) { compact = 1; m->format = "OS-9 6809 compact"; }
    else if (h[0] == 0x4a && h[1] == 0xfc) m->format = "OS-9 68k big-endian";
    else if (h[0] == 0xfc && h[1] == 0x4a) { le = 1; m->format = "OS-9 x86 little-endian"; }
    else if (h[0] == 0x54 && h[1] == 0x58) { le = 1; m->format = "Q9 Xtensa little-endian"; }
    else if (h[0] == 0x79 && h[1] == 0xff) { le = 1; m->format = "OS-9 ARM little-endian (ARM32/ARM64 unspecified)"; }
    else if (h[0] == 0xf0 && h[1] == 0x0d) m->format = "OS-9 PowerPC big-endian";
    else return -1;
    m->little = le; m->compact = compact;
    if (extent < (compact ? 9UL : 24UL) || read(ctx, 0, h, compact ? 9 : 24)) return 1;
    m->revision = compact ? 0 : q9_ident_u16(h + 2, le);
    if (compact) m->header_size = 9;
    else if (!le && h[0] == 0x4a) m->header_size = 48;
    else if (m->revision == 2) m->header_size = 88;
    else if (le && h[0] == 0xfc && m->revision == 1) m->header_size = 80;
    else return 1; /* Do not guess the layout of an unknown revision. */
    m->size = compact ? q9_ident_u16(h + 2, 0) : q9_ident_u32(h + 4, le);
    name = compact ? q9_ident_u16(h + 4, 0) : q9_ident_u32(h + 12, le);
    if (m->size < m->header_size + 3UL || m->size > extent ||
        name < m->header_size || name >= m->size - 3 || read(ctx, 0, h, m->header_size)) return 1;
    for (i = 0; i < m->header_size; i += compact ? 1 : 2)
        parity ^= compact ? h[i] : q9_ident_u16(h + i, le);
    m->good_parity = parity == (compact ? 255U : 65535U);
    m->owner = compact ? 0 : q9_ident_u32(h + 8, le);
    m->type_lang = compact ? ((unsigned int)(h[6] >> 4) << 8) | (h[6] & 15) : q9_ident_u16(h + 18, le);
    m->attr_rev = compact ? ((unsigned int)(h[7] & 0xf0) << 8) | (h[7] & 15) : q9_ident_u16(h + 20, le);
    m->edition = compact ? 0 : q9_ident_u16(h + 22, le);
    m->access = compact ? 0 : q9_ident_u16(h + 16, le);
    /* separate assignments: the 68k compiler qcir rejects a chain of member assignments */
    m->exec = 0; m->data = 0; m->stack = 0;
    if (!compact && m->header_size != 48) {
        m->exec = q9_ident_u32(h + 36, le); m->data = q9_ident_u32(h + 44, le); m->stack = q9_ident_u32(h + 48, le);
    } else if (!compact && (m->type_lang >> 8 == 1 || m->type_lang >> 8 == 2)) {
        if (name < 64 || m->size < 67 || read(ctx, 48, block, 16)) return 1;
        m->exec = q9_ident_u32(block, 0); m->data = q9_ident_u32(block + 8, 0); m->stack = q9_ident_u32(block + 12, 0);
    }
    for (i = 0;; i++) {
        unsigned char c;
        if (i >= sizeof(m->name) - 1 || name + i >= m->size - 3 || read(ctx, name + i, &c, 1)) return 1;
        if (compact) { m->name[i] = c & 127; if (c & 128) { m->name[i + 1] = 0; break; } }
        else { m->name[i] = c; if (!c) break; }
    }
    for (offset = 0; offset < m->size; offset += count) {
        count = m->size - offset > sizeof(block) ? sizeof(block) : (unsigned int)(m->size - offset);
        if (read(ctx, offset, block, count)) return 1;
        for (i = 0; i < count; i++) {
            unsigned int bit;
            crc ^= (unsigned long)block[i] << 16;
            for (bit = 0; bit < 8; bit++) crc = ((crc << 1) ^ ((crc & 0x800000UL) ? 0x800063UL : 0)) & 0xffffffUL;
        }
    }
    if (read(ctx, m->size - 3, tail, 3)) return 1;
    m->crc = (unsigned long)tail[0]<<16 | (unsigned long)tail[1]<<8 | tail[2];
    m->good_crc = crc == 0x800fe3UL;
    if (!compact && m->header_size != 48) {
        unsigned char zero;
        if (read(ctx, m->size - 4, &zero, 1)) return 1;
        if (zero) m->good_crc = 0;
    }
    return 0;
}
#endif
