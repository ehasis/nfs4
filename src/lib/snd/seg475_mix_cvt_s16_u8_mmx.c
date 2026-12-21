/* seg475: sound mixer, s16 to u8 conversion (mix_convert_s16_to_u8_mmx), cdecl.
   spec R06 T09: it was assembly (MMX), now C (mmx_emu.h). */
#include "nfs4.h"
#include "mmx_emu.h"

/* 2n words (n stereo frames) to 2n bytes: packuswb(psrlw(paddsw(w, w), 8)) xor the qword at 0x5c7af0. In blocks
   of 32 from the end, each read whole before it is written; as the original, the last block (and n <= 0) goes
   below the start of the buffers. spec R06 T09: it was assembly (MMX) */
/* 0x57b0f0 */
void __cdecl mix_convert_s16_to_u8_mmx(int n, short *src, unsigned char *dst)
{
    const unsigned char *x = (const unsigned char *)&DAT_005c7af0;
    unsigned char b[32];
    int c = 2 * n, k;

    do {
        for (k = 0; k < 32; k++)
            b[k] = MMX_PACKUSWB(MMX_PSRLW(MMX_PADDSW(src[c - 32 + k], src[c - 32 + k]), 8)) ^ x[k & 7];
        memcpy(dst + c - 32, b, 32);
        c -= 32;
    } while (c > 0);
}
