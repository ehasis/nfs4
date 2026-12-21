/* seg484: sound mixer, float -> signed 16-bit conversion. */
#include "nfs4.h"

/* Converts 'frames' stereo float frames (2 floats each) to 'frames * 2' shorts. The source
   buffer is overwritten with the biased values (float + magic constant). */
/* 0x57c1c0 */
void mix_convert_f32_to_s16(int frames, float *src, short *dst)
{
    float *p, *end;
    unsigned int bits;

    p = src;
    end = (float *)((char *)src + frames * 8);
    if (p >= end)
        return;
    do {
        *p = *p + DAT_005ab454;
        bits = *(unsigned int *)p & 0xfffff;
        p++;
        if (bits > 0x7fff && bits < 0xf8000) {
            /* out of range: clip */
            if (bits >= 0x80000)
                *dst = (short)0x8000;
            else
                *dst = 0x7fff;
        } else {
            *dst = (short)bits;
        }
        dst++;
    } while (p < end);
}
