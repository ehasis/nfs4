/* seg548: linear-interpolation resampler of mono float PCM (resamp_lerp_f32_mono), cdecl.
   spec R06 T10: it was assembly (x87), now C. */
#include "nfs4.h"

/* count output samples (none for count <= 0): out = x1 * f + x0 * (g_rs_f32m_one - f), f = F *
   g_rs_f32m_frac_scale with F the dword at g_rs_f32m_frac + 2, as resamp_lerp_f32_stereo.
   spec R06 T10: it was assembly (x87) */
/* 0x582c40 */
void resamp_lerp_f32_mono(int count, void *srcp, void *dstp, unsigned int *src_pos, unsigned int *frac,
                          unsigned int step, unsigned int frac_step)
{
    const float *src = srcp;
    float *dst = dstp;
    unsigned int f = *frac, pos = *src_pos, old;
    int k;

    g_rs_f32m_frac = f;
    for (k = 0; k < count; k++) {
        double ff = (double)*(int *)((char *)&g_rs_f32m_frac + 2) * g_rs_f32m_frac_scale;
        CC_F32 double gg = g_rs_f32m_one - ff;

        *dst++ = (float)(src[pos + 1] * ff + src[pos] * gg);
        old = f;
        f += frac_step;
        pos += step + (f < old);
        g_rs_f32m_frac = f;
    }
    *frac = f;
    *src_pos = pos;
}
