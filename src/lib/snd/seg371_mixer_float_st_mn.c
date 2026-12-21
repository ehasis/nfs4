/* seg371: mixer float stereo -> s16 mono output converter. */
#include "nfs4.h"

/* (L + R) of each stereo float frame, scaled and biased with the magic-number trick, then clipped
   to s16: the float result is stored back over src[2*i] and its low 20 mantissa bits are tested.
   Values in 0x8000..0x7ffff clip to 0x7fff, 0x80000..0xf7fff to 0x8000. cdecl, caller pops. */
/* 0x565d00 */
void mixer_float_stereo_to_s16_mono(int frames, float *src, short *dst)
{
    float *p = src;
    float *end = src + frames * 2;
    unsigned int bits;

    while (p < end) {
        *p = ((double)p[1] + (double)p[0]) * DAT_005aaa54 + DAT_005aaa5c;
        bits = *(unsigned int *)p & 0xfffff;
        p += 2;
        if (bits > 0x7fff && bits < 0xf8000)
            *dst = (bits < 0x80000) ? 0x7fff : (short)0x8000;
        else
            *dst = (short)bits;
        dst++;
    }
}
