/* seg476: sound mixer, gain doubling and buffer clear (mix_double_gain_s16_mmx, mix_zero_dwords), cdecl.
   spec R06 T09: it was assembly (MMX), now C (mmx_emu.h). */
#include "nfs4.h"
#include "mmx_emu.h"

/* 2n words (n stereo frames): dst = paddsw(src, src). In blocks of 32 words from the end, each read whole before
   it is written; as the original, the last block (and n <= 0) goes below the start of the buffers.
   spec R06 T09: it was assembly (MMX) */
/* 0x57b1a0 */
void __cdecl mix_double_gain_s16_mmx(int n, short *src, short *dst)
{
    short b[32];
    int c = 2 * n, k;

    do {
        for (k = 0; k < 32; k++)
            b[k] = MMX_PADDSW(src[c - 32 + k], src[c - 32 + k]);
        memcpy(dst + c - 32, b, sizeof b);
        c -= 32;
    } while (c > 0);
}

/* zeroes n dwords: in blocks of 16 while more than 15 are left, then one at a time; ends with emms
   (MMX_EMMS). spec R06 T09: it was assembly (MMX) */
/* 0x57b220 */
void __cdecl mix_zero_dwords(unsigned int *buf, int n)
{
    int c = n;

    if (c > 15) {
        c -= 15;
        do {
            memset(buf, 0, 64);
            buf += 16;
            c -= 16;
        } while (c > 0);
        c += 15;
    }
    for (; c > 0; c--)
        *buf++ = 0;
    MMX_EMMS();
}

/* g_lpc_hook of the MMX mixer: emms only (MMX_EMMS). spec R06 T09: it was assembly (orig_entries) */
/* 0x57b280 */
void __cdecl mix_emms_nop(void)
{
    MMX_EMMS();
}
