/* seg468: sound mixer kernels, unsigned 8-bit stereo (mixu8s_*): cdecl; the state holds the volume lanes
   (set_volume) and the slots of the kernels (install). spec R06 T09: they were assembly (MMX), now C lane by lane
   (mmx_emu.h). */
#include "nfs4.h"
#include "mmx_emu.h"

/* stores the mix and set_volume slots at +0x8/+0xc of the state and puts the kernels in them.
   spec R06 T09: it was assembly (MMX) */
/* 0x579f00 */
void __cdecl mixu8s_install(void *ctx, void **mix_slot, void **vol_slot)
{
    *(void ***)PSLOT_DATA((char *)ctx + 0x8) = mix_slot;
    *mix_slot = (void *)(uintptr_t)mixu8s_mix;
    *(void ***)PSLOT_DATA((char *)ctx + 0xc) = vol_slot;
    *vol_slot = (void *)(uintptr_t)mixu8s_set_volume;
}

/* volumes as MMX word lanes: left, right, left, right (dwords 0, 1), each (v & 0xff) << 8.
   spec R06 T09: it was assembly (MMX) */
/* 0x579f24 */
void __cdecl mixu8s_set_volume(void *ctx, int left, int right)
{
    unsigned int *v = ctx;

    v[0] = v[1] = (unsigned short)MMX_VOLW(left) | (unsigned int)(unsigned short)MMX_VOLW(right) << 16;
}

/* adds n stereo 8-bit frames (each sample << 8 as a signed word) times the left/right volumes (pmulhw) to n
   stereo frames of dst, with saturation.
   D14: in the blocks of 4 frames the original takes the low byte of each sample word from what MM4 (left half)
   and MM5 (right half) held (punpcklbw/punpckhbw), at the entry what the code before left there; this C starts
   them at 0 (and carries them from block to block as the original does), so it matches the original when they
   come in 0, and otherwise differs by junk byte x volume >> 16, at most 128 per 16-bit sample (about -48 dB).
   spec R06 T09: it was assembly (MMX) */
/* 0x579f47 */
void __cdecl mixu8s_mix(void *ctx, int n, unsigned char *src, short *dst)
{
    const short *v = (const short *)ctx;
    unsigned char m4[4] = { 0, 0, 0, 0 };      /* bytes 0..3 of MM4 */
    unsigned char m5[4] = { 0, 0, 0, 0 };      /* bytes 4..7 of MM5 */
    short w[8];
    int c, i;

    c = n;
    if ((c & 3) != 0) {
        c -= 4;
        if (c < 0)
            goto single;
    }
    do {
        for (i = 0; i < 4; i++) {
            w[i] = (short)(src[i] << 8 | m4[i]);
            w[4 + i] = (short)(src[4 + i] << 8 | m5[i]);
        }
        for (i = 0; i < 8; i++)
            dst[i] = MMX_PADDSW(dst[i], MMX_PMULHW(v[i & 3], w[i]));
        m4[0] = (unsigned char)w[0];
        m4[1] = (unsigned char)(w[0] >> 8);
        m4[2] = (unsigned char)w[1];
        m4[3] = (unsigned char)(w[1] >> 8);
        m5[0] = (unsigned char)w[6];
        m5[1] = (unsigned char)(w[6] >> 8);
        m5[2] = (unsigned char)w[7];
        m5[3] = (unsigned char)(w[7] >> 8);
        src += 8;
        dst += 8;
        c -= 4;
    } while (c > 0);
    if (c == 0)
        return;
single:
    c = -(c + 4);
    do {
        dst[0] = MMX_PADDSW(dst[0], MMX_PMULHW(v[0], (short)(src[0] << 8)));
        dst[1] = MMX_PADDSW(dst[1], MMX_PMULHW(v[1], (short)(src[1] << 8)));
        src += 2;
        dst += 2;
        c++;
    } while (c < 0);
}
