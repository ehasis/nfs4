/* seg546: linear-interpolation resamplers of signed 16-bit PCM (resamp_lerp_s16_mono, resamp_lerp_s16_stereo),
   cdecl. spec R06 T10: they were assembly (MMX), now C lane by lane (mmx_emu.h). */
#include "nfs4.h"
#include "mmx_emu.h"

#define RS_W0(x)    ((unsigned short)((((x) & 0xffff) | ((x) >> 16)) ^ 0xffff))
#define RS_W1(x)    ((unsigned short)((x) >> 16))
#define RS_D0(x)    ((unsigned short)(((((x) - 1) >> 16) | ((x) & 0xffff)) ^ 0xffff))

/* count output samples (at least one) between src[pos] and src[pos + 1], weighted by the fraction (pmaddwd with
   the weights >> 1); the output is bits 15..30 of the sum (no saturation). *src_pos and *frac advance by
   step:frac_step. spec R06 T10: it was assembly (MMX) */
/* 0x582a90 */
void resamp_lerp_s16_mono(int count, void *srcp, void *dstp, unsigned int *src_pos, unsigned int *frac,
                          unsigned int step, unsigned int frac_step)
{
    const short *src = srcp;
    short *dst = dstp;
    unsigned int f = *frac, pos = *src_pos, old, d0;
    unsigned short a0 = RS_W0(f), a1 = RS_W1(f), s0 = RS_D0(frac_step), s1 = RS_W1(frac_step);
    int c = count;

    do {
        d0 = (unsigned int)(src[pos] * (int)(a0 >> 1)) + (unsigned int)(src[pos + 1] * (int)(a1 >> 1));
        *dst++ = (short)(d0 >> 15);
        a0 = (unsigned short)(a0 + s0);
        a1 = (unsigned short)(a1 + s1);
        old = f;
        f += frac_step;
        pos += step + (f < old);
    } while (--c > 0);
    *frac = f;
    *src_pos = pos;
}

/* the stereo version: each channel sum >> 15 (arithmetic), saturated to a word. spec R06 T10: it was assembly
   (MMX) */
/* 0x582b10 */
void resamp_lerp_s16_stereo(int count, void *srcp, void *dstp, unsigned int *src_pos, unsigned int *frac,
                            unsigned int step, unsigned int frac_step)
{
    const short *src = srcp;
    short *dst = dstp;
    unsigned int f = *frac, pos = *src_pos, old;
    unsigned short a0 = RS_W0(f), a1 = RS_W1(f), s0 = RS_D0(frac_step), s1 = RS_W1(frac_step);
    int c = count, dl, dr;

    do {
        const short *p = src + pos * 2;

        dl = (int)((unsigned int)(p[0] * (int)(a0 >> 1)) + (unsigned int)(p[2] * (int)(a1 >> 1))) >> 15;
        dr = (int)((unsigned int)(p[1] * (int)(a0 >> 1)) + (unsigned int)(p[3] * (int)(a1 >> 1))) >> 15;
        dst[0] = MMX_SAT16(dl);
        dst[1] = MMX_SAT16(dr);
        dst += 2;
        a0 = (unsigned short)(a0 + s0);
        a1 = (unsigned short)(a1 + s1);
        old = f;
        f += frac_step;
        pos += step + (f < old);
    } while (--c > 0);
    *frac = f;
    *src_pos = pos;
}
