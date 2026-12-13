/* Host test for file fields and bounded, high-bit-terminated names. */
#include <assert.h>
#include <string.h>
#include "../q9_bytes.h"
#include "../q9_copy_name.h"

int main(void)
{
    unsigned char bytes[6] = {0};
    char high[] = {'a', (char)0xe2, 'x', 'y'};
    char plain[] = {'a', 'b', 'x', 'y'};
    char early[] = {'a', 0, 'x'};
    q9_mput32(bytes + 1, 0x89abcdefUL, 1);
    assert(q9_mget32(bytes + 1, 1) == 0x89abcdefUL);
    assert(q9_mget32(bytes + 1, 0) == 0xefcdab89UL);
    q9_mput32(bytes + 1, 0xfedcba98UL, 0);
    assert(q9_mget16(bytes + 1, 0) == 0xfedc);
    q9_mput16(bytes + 1, 0x1234, 1);
    q9_mput16(bytes + 3, 0xabcd, 0);
    assert(q9_mget16(bytes + 3, 1) == 0xcdab);
    assert(q9_mget32(bytes + 1, 0) == 0x3412abcdUL);
    assert(bytes[0] == 0 && bytes[5] == 0);
    q9_terminate_name(high, 3);
    q9_terminate_name(plain, 2);
    q9_terminate_name(early, 2);
    assert(!strcmp(high, "ab") && high[3] == 'y');
    assert(!strcmp(plain, "ab") && plain[3] == 'y');
    assert(!strcmp(early, "a") && early[2] == 'x');
    q9_terminate_name(plain, 0);
    assert(!plain[0]);
    return 0;
}
