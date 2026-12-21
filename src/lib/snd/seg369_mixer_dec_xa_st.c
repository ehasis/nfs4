/* seg369: mixer XA ADPCM stereo decoder. */
#include "nfs4.h"

/* the 4-bit XA ADPCM blocks of a stereo stream, 28 frames a block (2 header bytes + 28 data bytes), while
   st[0] > 0 (st[0] -= 28 a block). st: [0] frames left, [1..4] filter state A, B, C, D (floats as raw dwords: left
   s1, s2; right s1, s2, though the two halves of each byte swap their roles), [5] src (not written back), [6] dst
   (written back). Header byte 0: high nibble = filter of the left channel, low nibble = of the right one (k1 at
   0x5c7b30, k2 at 0x5c7b40); byte 1: the shift of each (a row of 16 floats of g_shift_float_tbl per shift). Each
   data byte gives a left sample (high nibble) and a right one (low nibble).
   Bit for bit as the x87 original (precision control 53 bits): the filter state goes through the float globals
   0x5c6220..0x5c622c (volatile here, as the original stores and reloads them), products and sums are doubles.
   spec R06 T08: it was assembly (seg369.asm) */
/* 0x565a90 */
void __cdecl mixer_decode_xa_adpcm_stereo(int *st)
{
    volatile float *g = (volatile float *)&DAT_005c6220;
    const float *k1t = (const float *)&DAT_005c7b30;
    const float *k2t = (const float *)&DAT_005c7b40;
    const float *shift = (const float *)&g_shift_float_tbl;
    unsigned char *src = *(unsigned char **)PSLOT(XaStereoSt, st, 0x14);   /* st[5], st[6]: pointer slots (XaStereoSt, R09b) */
    float *dst = *(float **)PSLOT(XaStereoSt, st, 0x18);
    int i;

    for (i = 0; i < 4; i++)
        ((volatile int *)g)[i] = st[1 + i];
    while (st[0] > 0) {
        CC_F32 double k1h, k2h, k1l, k2l, l, r;
        const float *th, *tl;
        unsigned int b;

        st[0] -= 28;
        k2l = k2t[src[0] & 15];
        k1l = k1t[src[0] & 15];
        k2h = k2t[src[0] >> 4];
        k1h = k1t[src[0] >> 4];
        th = shift + (src[1] >> 4) * 16;
        tl = shift + (src[1] & 15) * 16;
        src += 2;
        for (i = 0; i < 14; i++) {
            b = src[0];
            l = ((double)g[0] * k1h + (double)g[1] * k2h) + th[b >> 4];
            r = ((double)g[2] * k1l + (double)g[3] * k2l) + tl[b & 15];
            dst[0] = (float)l;
            g[1] = (float)l;
            dst[1] = (float)r;
            g[3] = (float)r;
            b = src[1];
            l = ((double)g[1] * k1h + (double)g[0] * k2h) + th[b >> 4];
            r = ((double)g[3] * k1l + (double)g[2] * k2l) + tl[b & 15];
            dst[2] = (float)l;
            g[0] = (float)l;
            dst[3] = (float)r;
            g[2] = (float)r;
            src += 2;
            dst += 4;
        }
    }
    *(float **)PSLOT(XaStereoSt, st, 0x18) = dst;
    for (i = 0; i < 4; i++)
        st[1 + i] = ((volatile int *)g)[i];
}
