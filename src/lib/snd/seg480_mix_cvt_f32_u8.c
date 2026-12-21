/* seg480: sound mixer, float -> unsigned 8-bit conversion. */
#include "nfs4.h"

/* Converts 'frames' stereo float frames (2 floats each) to 'frames * 2' unsigned bytes. The
   source buffer is overwritten with the biased values (float + magic constant). */
/* 0x57bd00 */
void mix_convert_f32_to_u8(int frames, float *src, unsigned char *dst)
{
    float *p, *end;
    unsigned int bits;

    p = src;
    end = (float *)((char *)src + frames * 8);
    if (p >= end)
        return;
    do {
        *p = *p + DAT_005ab42c;
        bits = *(unsigned int *)p & 0xfffff;
        p++;
        if (bits > 0x7fff && bits < 0xf8000) {
            /* out of range: clip */
            if (bits >= 0x80000)
                *dst = 0;
            else
                *dst = 0xff;
        } else {
            *dst = (unsigned char)(((bits >> 8) & 0xff) + 0x80);
        }
        dst++;
    } while (p < end);
}
