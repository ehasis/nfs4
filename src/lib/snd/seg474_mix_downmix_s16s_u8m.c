/* seg474: sound mixer, stereo s16 to unsigned 8-bit mono downmix (mix_downmix_s16s_to_u8m), cdecl.
   spec R06 T09: it was assembly (MMX), now C (mmx_emu.h). */
#include "nfs4.h"
#include "mmx_emu.h"

/* frame by frame from the last one: dst = high byte of paddsw(L, R) with the sign flipped. As the original, n <= 0
   still converts one frame, at index n - 1. spec R06 T09: it was assembly (MMX) */
/* 0x57b0b0 */
void __cdecl mix_downmix_s16s_to_u8m(int n, short *src, unsigned char *dst)
{
    int c = n;

    do {
        dst[c - 1] = (unsigned char)(((unsigned short)MMX_PADDSW(src[2 * c - 2], src[2 * c - 1]) ^ 0x8000) >> 8);
    } while (--c > 0);
}
