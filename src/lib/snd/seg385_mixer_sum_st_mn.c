/* seg385: mixer, stereo -> mono sum. */
#include "nfs4.h"

/* dst[i] = src[2i] + src[2i+1] for n frames (cdecl, caller pops) */
/* 0x568110 */
void mixer_sum_stereo_to_mono(int n, float *src, float *dst)
{
    float *end = dst + n;

    while (dst < end) {
        *dst = src[0] + src[1];
        dst++;
        src += 2;
    }
}
