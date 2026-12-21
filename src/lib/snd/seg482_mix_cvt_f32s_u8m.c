/* seg482: sound mixer, stereo float -> mono unsigned 8-bit conversion. */
#include "nfs4.h"

/* Converts 'frames' stereo float frames to 'frames' unsigned mono bytes ((L + R) scaled and
   biased with magic constants). The first float of each frame is overwritten. */
/* 0x57c0d0 */
void mix_convert_f32s_to_u8m(int frames, float *src, unsigned char *dst)
{
    float *p, *end;
    unsigned int bits;
    CC_F32 double s;

    p = src;
    end = (float *)((char *)src + frames * 8);
    if (p >= end)
        return;
    do {
        s = (double)p[1] + (double)p[0];
        *p = s * DAT_005ab444 + DAT_005ab44c;
        bits = *(unsigned int *)p & 0xfffff;
        p += 2;
        if (bits > 0x7f && bits < 0xfff80) {
            /* out of range: clip */
            if (bits >= 0x80000)
                *dst = 0;
            else
                *dst = 0xff;
        } else {
            *dst = (unsigned char)(bits + 0x80);
        }
        dst++;
    } while (p < end);
}
