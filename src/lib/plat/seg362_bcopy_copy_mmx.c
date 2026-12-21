/* seg362: platform library, bcopy helper: MMX (movq) variant; dst aligned to 8. */
#include "nfs4.h"

/* forward copy of n bytes: MMX movq moves in 128-byte blocks in the original (the caller issues emms).
   Same result as the original (byte/word/dword steps to align dst, bulk blocks, 4/2/1 byte tail);
   returns the end of dst (the original leaves it in EAX). A plain forward copy: for dst < src
   overlapping it behaves like memmove, exactly as the original's load-before-store blocks do. */
/* 0x564869 */
void *bcopy_copy_mmx(void *dst, void *src, unsigned int n)
{
    char *d = (char *)dst;
    char *s = (char *)src;

    if (((uintptr_t)d & 7) != 0) {
        if (((uintptr_t)d & 1) != 0 && n >= 1) { *d++ = *s++; n -= 1; }
        if (((uintptr_t)d & 2) != 0 && n >= 2) { *(unsigned short *)d = *(unsigned short *)s; d += 2; s += 2; n -= 2; }
        if (((uintptr_t)d & 4) != 0 && n >= 4) { *(unsigned int *)d = *(unsigned int *)s; d += 4; s += 4; n -= 4; }
    }
    while (n >= 8) {
        unsigned int lo = ((unsigned int *)s)[0];
        unsigned int hi = ((unsigned int *)s)[1];

        ((unsigned int *)d)[0] = lo;
        ((unsigned int *)d)[1] = hi;
        d += 8; s += 8; n -= 8;
    }
    if (n >= 4) { *(unsigned int *)d = *(unsigned int *)s; d += 4; s += 4; n -= 4; }
    if (n >= 2) { *(unsigned short *)d = *(unsigned short *)s; d += 2; s += 2; n -= 2; }
    if (n >= 1) { *d++ = *s++; }
    return d;
}

/* the entry one byte before (xchg eax, edx, then this function): the same copy with the first two arguments
   swapped. spec R06 T07: it was assembly */
/* 0x564868 */
void bcopy_copy_mmx_swapped(void *a, void *b, unsigned int n)
{
    bcopy_copy_mmx(b, a, n);
}
