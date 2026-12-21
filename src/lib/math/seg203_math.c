/* seg203: memory fill helpers (memfill with a dword pattern, memclear, memfill_byte). */
#include "nfs4.h"

/* Fill n bytes at dst with the dword pattern in EBX (third register argument). The original first
   stores the low byte/word/dword of the pattern until dst is 8-byte aligned, then dwords (qwords
   through the FPU), then the tail with dword/word/byte. Bytes of the tail always use the LOW part of
   the pattern (no rotation), reproduced here. n < 0 stores nothing. */
/* 0x547ca1 */
void memfill(void *dst, unsigned int n, unsigned int pattern)
{
    char *p = (char *)dst;
    int len = (int)n;
    unsigned int hi;

    if ((uintptr_t)p & 7) {
        if (((uintptr_t)p & 1) && len >= 1) {
            *p = (char)pattern;
            p += 1; len -= 1;
        }
        if (((uintptr_t)p & 2) && len >= 2) {
            *(unsigned short *)p = (unsigned short)pattern;
            p += 2; len -= 2;
        }
        if (((uintptr_t)p & 4) && len >= 4) {
            *(unsigned int *)p = pattern;
            p += 4; len -= 4;
        }
    }
    if (len < 0)
        return;
    /* bl == bh (and bl != 0xff): the 8-byte chunks go through fld/fst qword of {pattern, pattern}.
       The x87 quiets a signalling NaN on fld, so the high dword gets bit 19 set when it is a NaN
       exponent. Only reachable with patterns like 0x7ff0xxxx / 0xfff0xxxx (not with byte fills). */
    hi = pattern;
    if ((pattern & 0xff) == ((pattern >> 8) & 0xff) && (pattern & 0xff) != 0xff &&
        (pattern & 0x7ff00000u) == 0x7ff00000u)
        hi |= 0x00080000u;
    while (len >= 8) {
        ((unsigned int *)p)[0] = pattern;
        ((unsigned int *)p)[1] = hi;
        p += 8; len -= 8;
    }
    if (len & 4) {
        *(unsigned int *)p = pattern;
        p += 4;
    }
    if (len & 2) {
        *(unsigned short *)p = (unsigned short)pattern;
        p += 2;
    }
    if (len & 1)
        *p = (char)pattern;
}

/* zero n bytes */
/* 0x547c8c */
void memclear(void *dst, unsigned int n)
{
    memfill(dst, n, 0);
}

/* fill with one byte value: replicate it into the dword pattern, then fall into memfill */
/* 0x547c96 */
void memfill_byte(unsigned int *dst, unsigned int n, int value)
{
    unsigned int v = (unsigned int)value;
    v = (v & 0xffff00ffu) | ((v & 0xffu) << 8);   /* mov bh,bl */
    memfill(dst, n, v | (v << 16));
}
