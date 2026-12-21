/* seg370: mixer XA ADPCM mono decoder. */
#include "nfs4.h"

/* the 4-bit XA ADPCM blocks of a mono stream, 28 samples a block (1 header byte + 14 data bytes), while
   st[0] > 0 (st[0] -= 28 a block). st: [0] samples left, [1] s1, [2] s2 (floats as raw dwords), [3] src (not
   written back), [4] dst (written back). Header byte: high nibble = filter (k1 at 0x5c7b30, k2 at 0x5c7b40), low
   nibble = shift (a row of 16 floats of g_shift_float_tbl). Each data byte gives two samples, high nibble first:
   s = (s2 * k2 + s1 * k1) + shift[nibble].
   Bit for bit as the x87 original (precision control 53 bits): inside a block the history stays in registers as
   doubles; at the end of a block s1 and s2 go to the float globals 0x5c6230/0x5c6234 (volatile here) and the next
   block starts from them. spec R06 T08: it was assembly (seg370.asm) */
/* 0x565c10 */
void __cdecl mixer_decode_xa_adpcm_mono(int *st)
{
    volatile float *m = (volatile float *)&DAT_005c6230;
    const float *k1t = (const float *)&DAT_005c7b30;
    const float *k2t = (const float *)&DAT_005c7b40;
    const float *shift = (const float *)&g_shift_float_tbl;
    unsigned char *src = *(unsigned char **)PSLOT(XaMonoSt, st, 0xc);   /* st[3], st[4]: pointer slots (XaMonoSt, R09b) */
    float *dst = *(float **)PSLOT(XaMonoSt, st, 0x10);

    ((volatile int *)m)[0] = st[1];
    ((volatile int *)m)[1] = st[2];
    while (st[0] > 0) {
        CC_F32 double k1, k2, p, s1, a, c;
        const float *t;
        unsigned int b;
        int i;

        st[0] -= 28;
        k2 = k2t[src[0] >> 4];
        k1 = k1t[src[0] >> 4];
        t = shift + (src[0] & 15) * 16;
        p = (double)m[1] * k2;          /* s2 * k2 */
        s1 = m[0];
        a = c = 0.0;
        for (i = 0; i < 14; i++) {
            b = src[1 + i];
            a = (p + s1 * k1) + t[b >> 4];
            dst[2 * i] = (float)a;
            c = (s1 * k2 + a * k1) + t[b & 15];
            dst[2 * i + 1] = (float)c;
            p = a * k2;
            s1 = c;
        }
        m[1] = (float)a;
        m[0] = (float)c;
        src += 15;
        dst += 28;
    }
    st[1] = ((volatile int *)m)[0];
    st[2] = ((volatile int *)m)[1];
    *(float **)PSLOT(XaMonoSt, st, 0x10) = dst;
}
