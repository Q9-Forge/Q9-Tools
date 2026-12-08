/* Shared ELF identification. All multibyte fields are read from bytes. */
static unsigned int ident_elf_u16(const unsigned char *p, int little)
{
    if (little) return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
    return ((unsigned int)p[0] << 8) | p[1];
}

static const char *ident_elf_machine(unsigned int machine, unsigned int elf_class)
{
    switch (machine) {
    case 3: return "x86";
    case 4: return "Motorola 68000";
    case 20: return "PowerPC";
    case 21: return "PowerPC64";
    case 40: return "ARM";
    case 46: return "Hitachi H8/300";
    case 47: return "Hitachi H8/300H";
    case 48: return "Hitachi H8S";
    case 62: return "x86-64 (x64)";
    case 183: return "AArch64";
    case 243: return elf_class == 1 ? "RISC-V 32" : "RISC-V 64";
    default: return "unknown";
    }
}

static const char *ident_elf_type(unsigned int type)
{
    switch (type) {
    case 0: return "none";
    case 1: return "relocatable";
    case 2: return "executable";
    case 3: return "shared object";
    case 4: return "core";
    default: return "other";
    }
}

/* Returns -1 for another format, 1 for an invalid ELF, 0 for ELF. */
static int ident_elf(FILE *file, const char *path, int quiet)
{
    unsigned char b[64];
    size_t n;
    unsigned int type, machine, size;
    int little;
    rewind(file);
    n = fread(b, 1, sizeof b, file);
    rewind(file);
    if (n < 4 || b[0] != 0x7f || b[1] != 'E' || b[2] != 'L' || b[3] != 'F')
        return -1;
    if (n < 16 || (b[4] != 1 && b[4] != 2) || (b[5] != 1 && b[5] != 2) || b[6] != 1) {
        fprintf(stderr, "ident: invalid ELF identification in '%s'\015", path);
        return 1;
    }
    size = b[4] == 1 ? 52 : 64;
    if (n < size) {
        fprintf(stderr, "ident: incomplete ELF header in '%s'\015", path);
        return 1;
    }
    little = b[5] == 1;
    type = ident_elf_u16(b + 16, little);
    machine = ident_elf_u16(b + 18, little);
    if (quiet)
        printf("%s ELF%u %s %s\015", path, b[4] == 1 ? 32 : 64,
               ident_elf_machine(machine, b[4]), ident_elf_type(type));
    else {
        printf("Format: ELF%u, %s-endian\015", b[4] == 1 ? 32 : 64,
               little ? "little" : "big");
        printf("Type: %s (%u)  Machine: %s (%u)\015",
               ident_elf_type(type), type, ident_elf_machine(machine, b[4]), machine);
        printf("ELF identification version: %u  OS ABI: %u  ABI version: %u\015",
               b[6], b[7], b[8]);
    }
    return 0;
}
