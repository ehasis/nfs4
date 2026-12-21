/* seg469: sound mixer kernels, signed 16-bit mono (mixs16m_*): cdecl; the state holds the volume lanes
   (set_volume) and the slots of the kernels (install). spec R06 T09: they were assembly (MMX), now C lane by lane
   (mmx_emu.h). */
#include "nfs4.h"
#include "mmx_emu.h"

/* stores the mix and set_volume slots at +0x10/+0x14 of the state and puts the kernels in them.
   spec R06 T09: it was assembly (MMX) */
/* 0x579fd0 */
void __cdecl mixs16m_install(void *ctx, void **mix_slot, void **vol_slot)
{
    *(void ***)PSLOT_DATA((char *)ctx + 0x10) = mix_slot;
    *mix_slot = (void *)(uintptr_t)mixs16m_mix;
    *(void ***)PSLOT_DATA((char *)ctx + 0x14) = vol_slot;
    *vol_slot = (void *)(uintptr_t)mixs16m_set_volume;
}

/* volumes as MMX word lanes: 4 x left (dwords 0, 1), 4 x right (dwords 2, 3), each (v & 0xff) << 8.
   spec R06 T09: it was assembly (MMX) */
/* 0x579ff4 */
void __cdecl mixs16m_set_volume(void *ctx, int left, int right)
{
    unsigned int *v = ctx;
    unsigned int l = (unsigned short)MMX_VOLW(left), r = (unsigned short)MMX_VOLW(right);

    v[0] = v[1] = l | l << 16;
    v[2] = v[3] = r | r << 16;
}

/* adds n mono 16-bit samples times the left and right volumes (pmulhw) to n stereo frames of dst, with
   saturation. spec R06 T09: it was assembly (MMX) */
/* 0x57a02d */
void __cdecl mixs16m_mix(void *ctx, int n, short *src, short *dst)
{
    const short *vl = (const short *)ctx, *vr = (const short *)ctx + 4;
    int c, i;

    c = n;
    if ((c & 3) != 0) {
        c -= 4;
        if (c < 0)
            goto single;
    }
    do {
        for (i = 0; i < 4; i++) {
            dst[2 * i] = MMX_PADDSW(dst[2 * i], MMX_PMULHW(vl[i], src[i]));
            dst[2 * i + 1] = MMX_PADDSW(dst[2 * i + 1], MMX_PMULHW(vr[i], src[i]));
        }
        src += 4;
        dst += 8;
        c -= 4;
    } while (c > 0);
    if (c == 0)
        return;
single:
    c = -(c + 4);
    do {
        dst[0] = MMX_PADDSW(dst[0], MMX_PMULHW(vl[0], src[0]));
        dst[1] = MMX_PADDSW(dst[1], MMX_PMULHW(vr[0], src[0]));
        src++;
        dst += 2;
        c++;
    } while (c < 0);
}
