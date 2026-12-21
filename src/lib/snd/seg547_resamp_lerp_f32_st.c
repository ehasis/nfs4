/* seg547: linear-interpolation resampler of stereo float PCM (resamp_lerp_f32_stereo), cdecl.
   spec R06 T10: it was assembly (x87), now C. */
#include "nfs4.h"

/* count output frames (at least one): f = F * g_rs_f32s_frac_scale and out = x1 * f + x0 * (g_rs_f32s_one - f)
   per channel, with F the dword at g_rs_f32s_frac + 2 (the high word of the fraction and, as in the original,
   the 2 bytes that follow it). The fraction is kept in g_rs_f32s_frac at each step. spec R06 T10: it was
   assembly (x87) */
/* 0x582bb0 */
void resamp_lerp_f32_stereo(int count, void *srcp, void *dstp, unsigned int *src_pos, unsigned int *frac,
                            unsigned int step, unsigned int frac_step)
{
    const float *src = srcp;
    float *dst = dstp;
    unsigned int f = *frac, pos = *src_pos, old;
    int c = count;

    g_rs_f32s_frac = f;
    do {
        const float *p = src + pos * 2;
        double ff = (double)*(int *)((char *)&g_rs_f32s_frac + 2) * g_rs_f32s_frac_scale;
        CC_F32 double gg = g_rs_f32s_one - ff;

        dst[0] = (float)(p[2] * ff + p[0] * gg);
        dst[1] = (float)(p[3] * ff + p[1] * gg);
        dst += 2;
        old = f;
        f += frac_step;
        pos += step + (f < old);
        g_rs_f32s_frac = f;
    } while (--c > 0);
    *frac = f;
    *src_pos = pos;
}
