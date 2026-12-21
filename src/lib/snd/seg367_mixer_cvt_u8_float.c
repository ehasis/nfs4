/* seg367: mixer u8 -> float sample conversion. */
#include "nfs4.h"

/* dst[i] = the float of g_s8_to_float for src[i], copied as raw dwords (the original works 4 at a time); nothing
   for n <= 0. spec R06 T08: it was assembly (seg367.asm) */
/* 0x5659a0 */
void __cdecl mixer_convert_u8_to_float(int n, unsigned char *src, float *dst)
{
    const unsigned int *tbl = (const unsigned int *)&g_s8_to_float;
    unsigned int *d = (unsigned int *)dst;
    int i;

    for (i = 0; i < n; i++)
        d[i] = tbl[src[i]];
}
