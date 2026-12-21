/* seg407: font string reading (fontstr_*): byte / mapped char / double-byte char. */
#include "nfs4.h"

/* returns *pp and advances it. The original zero-extends into the whole EAX (xor ecx,ecx; mov cl,..; mov eax,ecx)
   and its callers (sfont reader pointer) use all 32 bits, so the return type is unsigned int, not unsigned char. */
/* 0x56c9b0 */
unsigned int fontstr_read_byte(unsigned char **pp)
{
    unsigned char *p = *pp;

    *pp = p + 1;
    return *p;
}

/* 0x20..0x7f -> 16-bit value of the table at 0x5c6f8c, other codes unchanged */
/* 0x56c9d0 */
unsigned int fontstr_map_char(unsigned int c)
{
    if ((int)c >= 0x20 && (int)c <= 0x7f)
        return (*(unsigned short *)((char *)&g_compat_tbl + c * 2));
    return c;
}

/* first byte with bit 7: two bytes big endian; else one byte through fontstr_map_char */
/* 0x56c9f0 */
unsigned int fontstr_read_char(unsigned char **pp)
{
    unsigned char *p = *pp;
    unsigned int c = *p++;

    if (c & 0x80) {
        c = (c << 8) | *p++;
        *pp = p;
        return c & 0xffff;
    }
    c = fontstr_map_char(c & 0xffff);
    *pp = p;
    return c & 0xffff;
}
