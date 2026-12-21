/* seg629: ADPCM block decoder, 16-bit stereo (adpcm_decode_block_s16_stereo), cdecl.
   spec R06 T10: it was assembly (MMX), now C lane by lane. */
#include "nfs4.h"

/* the state lies in the mixer channel (g_mx_chans + 0xc, data block): its pointers are DFIELD members read in the
   mirror by DPTR (R09b) */
typedef struct AdpcmStereo {
    int left;                   /* 0x00 */
    short hl0, hl1;             /* 0x04 */
    short hr0, hr1;             /* 0x08 */
    DFIELD(unsigned char *, src);   /* 0x0c not written back */
    DFIELD(short *, dst);           /* 0x10 */
} AdpcmStereo;

#define PMADD(a0, a1, b0, b1)  ((unsigned int)((int)(a0) * (int)(b0)) + (unsigned int)((int)(a1) * (int)(b1)))

/* as adpcm_decode_block_s16_mono with two channels: blocks of 30 bytes (filters L/R, shifts L/R, then 28 bytes,
   high nibble left, low nibble right) into 28 frames. spec R06 T10: it was assembly (MMX) */
/* 0x587fb0 */
void adpcm_decode_block_s16_stereo(int *state)
{
    AdpcmStereo *s = (AdpcmStereo *)state;
    const unsigned char *src = DPTR(unsigned char *, s->src);
    short *dst = DPTR(short *, s->dst), l0 = s->hl0, l1 = s->hl1, r0 = s->hr0, r1 = s->hr1;
    const short *cal, *car, *cbl, *cbr;
    const int *rowl, *rowr;
    unsigned int d;
    int i;

    while (s->left > 0) {
        s->left -= 0x1c;
        dst += 0x38;
        cal = (const short *)(&g_adpcm_coef_a + (src[0] >> 4));
        car = (const short *)(&g_adpcm_coef_a + (src[0] & 0xf));
        cbl = (const short *)(&g_adpcm_coef_b + (src[0] >> 4));
        cbr = (const short *)(&g_adpcm_coef_b + (src[0] & 0xf));
        rowl = &g_shift_int_tbl + (src[1] >> 4) * 16;
        rowr = &g_shift_int_tbl + (src[1] & 0xf) * 16;
        src += 0x1e;
        for (i = -28; i < 0; i += 2) {
            d = PMADD(l0, l1, cal[0], cal[1]) + (unsigned int)rowl[src[i] >> 4];
            l0 = (short)(d >> 8);
            d = PMADD(r0, r1, car[0], car[1]) + (unsigned int)rowr[src[i] & 0xf];
            r0 = (short)(d >> 8);
            d = PMADD(l0, l1, cbl[0], cbl[1]) + (unsigned int)rowl[src[i + 1] >> 4];
            l1 = (short)((d << 8) >> 16);
            d = PMADD(r0, r1, cbr[0], cbr[1]) + (unsigned int)rowr[src[i + 1] & 0xf];
            r1 = (short)((d << 8) >> 16);
            dst[2 * i] = l0;
            dst[2 * i + 1] = r0;
            dst[2 * i + 2] = l1;
            dst[2 * i + 3] = r1;
        }
    }
    s->hl0 = l0;
    s->hl1 = l1;
    s->hr0 = r0;
    s->hr1 = r1;
    DPTR(short *, s->dst) = dst;
}
