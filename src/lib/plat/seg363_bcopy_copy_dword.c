/* seg363: platform library, bcopy helper: dword variant; dst aligned to 4. */
#include "nfs4.h"

/* forward copy of n bytes: dword moves in 32-byte blocks in the original.
   Same result as the original (byte/word/dword steps to align dst, bulk blocks, 4/2/1 byte tail);
   returns the end of dst (the original leaves it in EAX). A plain forward copy: for dst < src
   overlapping it behaves like memmove, exactly as the original's load-before-store blocks do. */
/* 0x5649f1 */
void *bcopy_copy_dword(void *dst, void *src, unsigned int n)
{
    char *d = (char *)dst;
    char *s = (char *)src;

    if (((uintptr_t)d & 3) != 0) {
        if (((uintptr_t)d & 1) != 0 && n >= 1) { *d++ = *s++; n -= 1; }
        if (((uintptr_t)d & 2) != 0 && n >= 2) { *(unsigned short *)d = *(unsigned short *)s; d += 2; s += 2; n -= 2; }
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
/* 0x5649f0 */
void bcopy_copy_dword_swapped(void *a, void *b, unsigned int n)
{
    bcopy_copy_dword(b, a, n);
}
