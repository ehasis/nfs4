/* seg483: sound mixer, buffer clear without MMX (mix_zero_dwords_unrolled), cdecl. spec R06 T09: it was assembly. */
#include "nfs4.h"

/* zeroes n dwords: in blocks of 16 while more than 15 are left, then one at a time. spec R06 T09: it was assembly */
/* 0x57c150 */
void __cdecl mix_zero_dwords_unrolled(unsigned int *buf, int n)
{
    int c = n;

    if (c > 15) {
        c -= 15;
        do {
            memset(buf, 0, 64);
            buf += 16;
            c -= 16;
        } while (c > 0);
        c += 15;
    }
    for (; c > 0; c--)
        *buf++ = 0;
}
