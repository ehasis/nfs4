/* seg467: sound mixer kernels, unsigned 8-bit mono (mixu8m_*): cdecl; the state holds the volume lanes (set_volume)
   and the slots of the kernels (install). spec R06 T09: they were assembly (MMX), now C lane by lane (mmx_emu.h). */
#include "nfs4.h"
#include "mmx_emu.h"

/* stores the mix and set_volume slots at +0x10/+0x14 of the state and puts the kernels in them.
   spec R06 T09: it was assembly (MMX) */
/* 0x579e00 */
void __cdecl mixu8m_install(void *ctx, void **mix_slot, void **vol_slot)
{
    *(void ***)PSLOT_DATA((char *)ctx + 0x10) = mix_slot;
    *mix_slot = (void *)(uintptr_t)mixu8m_mix;
    *(void ***)PSLOT_DATA((char *)ctx + 0x14) = vol_slot;
    *vol_slot = (void *)(uintptr_t)mixu8m_set_volume;
}

/* volumes as MMX word lanes: 4 x left (dwords 0, 1), 4 x right (dwords 2, 3), each (v & 0xff) << 8.
   spec R06 T09: it was assembly (MMX) */
/* 0x579e24 */
void __cdecl mixu8m_set_volume(void *ctx, int left, int right)
{
    unsigned int *v = ctx;
    unsigned int l = (unsigned short)MMX_VOLW(left), r = (unsigned short)MMX_VOLW(right);

    v[0] = v[1] = l | l << 16;
    v[2] = v[3] = r | r << 16;
}

/* adds n mono 8-bit samples (each sample << 8 as a signed word) times the left and right volumes (pmulhw) to n
   stereo frames of dst, with saturation.
   D14: in the blocks of 4 the original takes the low byte of each sample word from what MM6 held (punpcklbw
   mm6,mm5), at the entry what the code before left there; this C starts that register at 0 (and carries it from
   block to block as the original does), so it matches the original when MM6 comes in 0, and otherwise differs
   by junk byte x volume >> 16, at most 128 per 16-bit sample (about -48 dB). spec R06 T09: it was assembly (MMX) */
/* 0x579e5d */
void __cdecl mixu8m_mix(void *ctx, int n, unsigned char *src, short *dst)
{
    const short *vl = (const short *)ctx, *vr = (const short *)ctx + 4;
    unsigned char m6[4] = { 0, 0, 0, 0 };      /* the low 4 bytes of MM6 */
    short w[4], l, r;
    int c, i;

    c = n;
    if ((c & 3) != 0) {
        c -= 4;
        if (c < 0)
            goto single;
    }
    do {
        for (i = 0; i < 4; i++)
            w[i] = (short)(src[i] << 8 | m6[i]);
        for (i = 0; i < 4; i++) {
            l = MMX_PMULHW(vl[i], w[i]);
            r = MMX_PMULHW(vr[i], w[i]);
            dst[2 * i] = MMX_PADDSW(dst[2 * i], l);
            dst[2 * i + 1] = MMX_PADDSW(dst[2 * i + 1], r);
        }
        m6[0] = (unsigned char)w[0];
        m6[1] = (unsigned char)(w[0] >> 8);
        m6[2] = (unsigned char)w[1];
        m6[3] = (unsigned char)(w[1] >> 8);
        src += 4;
        dst += 8;
        c -= 4;
    } while (c > 0);
    if (c == 0)
        return;
single:
    c = -(c + 4);
    do {
        w[0] = (short)(src[0] << 8);
        dst[0] = MMX_PADDSW(dst[0], MMX_PMULHW(vl[0], w[0]));
        dst[1] = MMX_PADDSW(dst[1], MMX_PMULHW(vr[0], w[0]));
        src++;
        dst += 2;
        c++;
    } while (c < 0);
}
