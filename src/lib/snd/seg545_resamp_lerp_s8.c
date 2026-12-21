/* seg545: linear-interpolation resamplers of signed 8-bit PCM (resamp_lerp_s8_mono, resamp_lerp_s8_stereo), cdecl.
   spec R06 T10: they were assembly (MMX), now C lane by lane (mmx_emu.h). */
#include "nfs4.h"
#include "mmx_emu.h"

/* the two weights of a 16.16 fraction as the original keeps them in word lanes: (~lo | hi) & 0xffff, hi */
#define RS_W0(x)    ((unsigned short)((((x) & 0xffff) | ((x) >> 16)) ^ 0xffff))
#define RS_W1(x)    ((unsigned short)((x) >> 16))
#define RS_D0(x)    ((unsigned short)(((((x) - 1) >> 16) | ((x) & 0xffff)) ^ 0xffff))

/* count output samples (at least one) between src[pos] and src[pos + 1], weighted by the fraction; *src_pos and
   *frac advance by step:frac_step (frac_step in the high word). Each sample is (s << 8 | j) with j the low byte
   of the previous output word (pmaddwd of the original), the output the low byte of the sum >> 23 (no
   saturation). D14: for the first sample the original takes j from what MM0 held; the C starts it at 0.
   spec R06 T10: it was assembly (MMX) */
/* 0x582970 */
void resamp_lerp_s8_mono(int count, void *srcp, void *dstp, unsigned int *src_pos, unsigned int *frac,
                         unsigned int step, unsigned int frac_step)
{
    const unsigned char *src = srcp;
    unsigned char *dst = dstp;
    unsigned int f = *frac, pos = *src_pos, old, m = 0, d0;
    unsigned short a0 = RS_W0(f), a1 = RS_W1(f), s0 = RS_D0(frac_step), s1 = RS_W1(frac_step);
    int c = count;

    do {
        short w0 = (short)(src[pos] << 8 | (m & 0xff)), w1 = (short)(src[pos + 1] << 8 | (m >> 8 & 0xff));

        d0 = (unsigned int)(w0 * (int)(a0 >> 1)) + (unsigned int)(w1 * (int)(a1 >> 1));
        m = d0 >> 23;
        *dst++ = (unsigned char)m;
        a0 = (unsigned short)(a0 + s0);
        a1 = (unsigned short)(a1 + s1);
        old = f;
        f += frac_step;
        pos += step + (f < old);
    } while (--c > 0);
    *frac = f;
    *src_pos = pos;
}

/* signed char saturation of a word, as packsswb */
#define RS_SAT8(x)  ((signed char)((x) > 127 ? 127 : (x) < -128 ? -128 : (x)))

/* the stereo version: frames of 2 bytes, each output frame 2 bytes, written as 4 (the original stores a dword:
   the last call also writes 2 bytes past the end, packsswb of the source bytes). Each channel sum is >> 23
   (arithmetic) and saturated. D14: the low byte of each sample word comes from the previous output dword (MM0),
   for the first frame from what MM0 held; the C starts it at 0. spec R06 T10: it was assembly (MMX) */
/* 0x5829f0 */
void resamp_lerp_s8_stereo(int count, void *srcp, void *dstp, unsigned int *src_pos, unsigned int *frac,
                           unsigned int step, unsigned int frac_step)
{
    const unsigned char *src = srcp;
    unsigned char *dst = dstp;
    unsigned int f = *frac, pos = *src_pos, old;
    unsigned char j[4] = { 0, 0, 0, 0 };
    unsigned short a0 = RS_W0(f), a1 = RS_W1(f), s0 = RS_D0(frac_step), s1 = RS_W1(frac_step);
    int c = count, k, dl, dr, t;

    do {
        const unsigned char *p = src + pos * 2;
        short wl0 = (short)(p[0] << 8 | j[0]), wl1 = (short)(p[2] << 8 | j[1]);
        short wr0 = (short)(p[1] << 8 | j[2]), wr1 = (short)(p[3] << 8 | j[3]);
        int x[2];

        dl = (int)((unsigned int)(wl0 * (int)(a0 >> 1)) + (unsigned int)(wl1 * (int)(a1 >> 1))) >> 23;
        dr = (int)((unsigned int)(wr0 * (int)(a0 >> 1)) + (unsigned int)(wr1 * (int)(a1 >> 1))) >> 23;
        /* the high half of the packs: the source dwords [p0 p2 p1 p3] and [p2 p4 p3 p5] */
        x[0] = (int)(p[0] | p[2] << 8 | p[1] << 16 | (unsigned int)p[3] << 24);
        x[1] = (int)(p[2] | p[4] << 8 | p[3] << 16 | (unsigned int)p[5] << 24);
        j[0] = (unsigned char)RS_SAT8(MMX_SAT16(dl));
        j[1] = (unsigned char)RS_SAT8(MMX_SAT16(dr));
        for (k = 0; k < 2; k++) {
            t = MMX_SAT16(x[k]);
            j[2 + k] = (unsigned char)RS_SAT8(t);
        }
        memcpy(dst, j, 4);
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
