/* seg628: ADPCM block decoder, 16-bit mono (adpcm_decode_block_s16_mono), cdecl.
   spec R06 T10: it was assembly (MMX), now C lane by lane. */
#include "nfs4.h"

/* state: bytes left, the two history words, source, destination; it lies in the mixer channel (g_mx_chans + 0xc,
   data block), so its pointers are DFIELD members read in the mirror by DPTR (R09b) */
typedef struct AdpcmMono {
    int left;                   /* 0x00 */
    short h0, h1;               /* 0x04 */
    DFIELD(unsigned char *, src);   /* 0x08 not written back */
    DFIELD(short *, dst);           /* 0x0c */
} AdpcmMono;

/* a pmaddwd lane: a0 * b0 + a1 * b1 on 32 bits */
#define PMADD(a0, a1, b0, b1)  ((unsigned int)((int)(a0) * (int)(b0)) + (unsigned int)((int)(a1) * (int)(b1)))

/* decodes blocks of 15 bytes (header: filter << 4 | shift, then 14 bytes of 2 nibbles) into 28 samples while
   left > 0 (left -= 28 per block). The filters come from g_adpcm_coef_a/b (2 words each; filters past 3 read the
   data that follows, as the original), the nibbles from the row 'shift' of g_shift_int_tbl. The history is
   kept as the original keeps it in MM3: the first sample of a pair replaces h0, the second h1.
   spec R06 T10: it was assembly (MMX) */
/* 0x587f00 */
void adpcm_decode_block_s16_mono(int *state)
{
    AdpcmMono *s = (AdpcmMono *)state;
    const unsigned char *src = DPTR(unsigned char *, s->src);
    short *dst = DPTR(short *, s->dst), h0 = s->h0, h1 = s->h1;
    const short *ca, *cb;
    const int *row;
    unsigned int d;
    int i;

    while (s->left > 0) {
        s->left -= 0x1c;
        dst += 0x1c;
        ca = (const short *)(&g_adpcm_coef_a + (src[0] >> 4));
        cb = (const short *)(&g_adpcm_coef_b + (src[0] >> 4));
        row = &g_shift_int_tbl + (src[0] & 0xf) * 16;
        src += 15;
        for (i = -14; i < 0; i++) {
            d = PMADD(h0, h1, ca[0], ca[1]) + (unsigned int)row[src[i] >> 4];
            h0 = (short)((d << 8) >> 16);
            d = PMADD(h0, h1, cb[0], cb[1]) + (unsigned int)row[src[i] & 0xf];
            h1 = (short)(d >> 8);
            dst[2 * i] = h0;
            dst[2 * i + 1] = h1;
        }
    }
    s->h0 = h0;
    s->h1 = h1;
    DPTR(short *, s->dst) = dst;
}
