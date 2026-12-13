/* Copied module names may end in NUL or a high-bit final character.
 * The caller provides length bytes plus one spare byte for the terminator. */
#ifndef Q9_COPY_NAME_H
#define Q9_COPY_NAME_H
static void q9_terminate_name(char *name, unsigned long length)
{
    unsigned long i;
    for (i = 0; i < length; ++i) {
        unsigned char byte = (unsigned char)name[i];
        if (!byte) return;
        if (byte & 0x80) {
            name[i] = (char)(byte & 0x7f);
            name[i + 1] = 0;
            return;
        }
    }
    name[length] = 0;
}
#endif
