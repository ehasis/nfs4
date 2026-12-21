/* seg368: mixer s16 -> float sample conversion. */
#include "nfs4.h"

/* dst[i] = (float)src[i] (exact: fild word / fstp dword; the original works 8 at a time); nothing for n <= 0.
   spec R06 T08: it was assembly (seg368.asm) */
/* 0x565a20 */
void __cdecl mixer_convert_s16_to_float(int n, short *src, float *dst)
{
    int i;

    for (i = 0; i < n; i++)
        dst[i] = (float)src[i];
}
