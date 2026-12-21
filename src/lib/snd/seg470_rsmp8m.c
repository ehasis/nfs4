/* seg470: sound mixer, linear resampler for signed 8-bit mono (rsmp8m_*), cdecl.
   spec R06 T09: the kernels mixs16s_* (MMX) and the init/set_step of the resampler were assembly; the old
   rsmp8m_install_linear/passthrough (0x57a440/0x57a4a0) were tails of the set_step. */
#include "nfs4.h"
#include "mmx_emu.h"

/* resampler state (8-bit mono) */
typedef struct RsS8m {
    unsigned int pos;           /* 0x00 integer source position */
    unsigned int frac;          /* 0x04 16-bit fraction (high word kept 0) */
    unsigned int step;          /* 0x08 16.16 step per output sample */
    signed char last;           /* 0x0c sample kept for the next call (upscale) */
    signed char prev;           /* 0x0d last source sample of the previous call */
    unsigned char has_last;     /* 0x0e */
    unsigned char primed;       /* 0x0f */
    signed char carry;          /* 0x10 */
} RsS8m;

/* original resampling kernel (hand-written asm, stays in the original image) */
typedef void (__cdecl *resamp_lerp_fn)(int count, void *src, void *dst, void *src_pos,
                                       unsigned int *frac, unsigned int step_hi, unsigned int step_lo);
#define resamp_lerp_s8_mono_fn ((resamp_lerp_fn)(uintptr_t)resamp_lerp_s8_mono)

/* number of source samples needed for out_frames output samples (downsampling); stores the carry */
/* 0x57a1b0 */
int rsmp8m_plan_input_count(void *rsp, int out_frames)
{
    RsS8m *rs = rsp;
    int need, n;

    need = (int)(((unsigned int)(out_frames - 1) * rs->step + rs->frac) >> 16) + 1;
    n = need + rs->carry;
    if (rs->primed == 0)
        n++;
    rs->carry = (signed char)((((unsigned int)out_frames * rs->step + rs->frac) >> 16) - need);
    return n;
}

/* same for upsampling (the has_last flag acts as the carry here) */
/* 0x57a200 */
int rsmp8m_get_input_needed(void *rsp, int out_frames)
{
    RsS8m *rs = rsp;
    int n;

    n = (int)(((unsigned int)(out_frames - 1) * rs->step + rs->frac) >> 16) + 1;
    if (rs->primed == 0)
        n++;
    return n - rs->has_last;
}

/* 'count' output samples from src into **out; the last one is computed here, the rest by the asm kernel */
/* 0x57a22c */
void rsmp8m_resample_block(void *rsp, int count, signed char *src, signed char **outp)
{
    RsS8m *rs = rsp;
    signed char *out;
    unsigned int tmp, f, a, b;
    int last;

    if (rs->primed) {
        src = src - 1;
        *src = rs->prev;
    }
    out = *outp;
    last = count - 1;
    if (last != 0) {
        tmp = rs->frac << 16;
        resamp_lerp_s8_mono_fn(last, src, out, rs, &tmp, rs->step >> 16, rs->step << 16);
        rs->frac = tmp >> 16;
    }
    f = rs->frac;
    a = (unsigned int)(src[rs->pos] * 256 * (int)(0xffff - f)) >> 16;
    b = (unsigned int)(src[rs->pos + 1] * 256 * (int)f) >> 16;
    out[last] = (signed char)((int)(a + b) >> 8);
    rs->prev = src[rs->pos + 1];
    rs->frac += rs->step;
    rs->pos += rs->frac >> 16;
    rs->frac &= 0xffff;
    rs->pos = rs->carry;                /* original quirk: pos is overwritten with the carry byte */
    rs->primed = 1;
}

/* no resampling (step 1.0): output pointer = input pointer */
/* 0x57a300 */
void rsmp8m_passthrough_store(void *rs, int count, void *src, void **out)
{
    (void)rs;
    (void)count;
    *out = src;
}

/* like rsmp8m_resample_block but also primes the last sample when the fraction wraps */
/* 0x57a30c */
void rsmp8m_resample_block_carry(void *rsp, int count, signed char *src, signed char **outp)
{
    RsS8m *rs = rsp;
    signed char *out;
    unsigned int tmp, f, a, b;
    int last;

    if (rs->primed) {
        src = src - 1;
        *src = rs->prev;
    }
    if (rs->has_last) {
        src = src - 1;
        *src = rs->last;
    }
    rs->pos = 0;
    out = *outp;
    last = count - 1;
    if (last != 0) {
        tmp = rs->frac << 16;
        resamp_lerp_s8_mono_fn(last, src, out, rs, &tmp, rs->step >> 16, rs->step << 16);
        rs->frac = tmp >> 16;
    }
    f = rs->frac;
    a = (unsigned int)(src[rs->pos] * 256 * (int)(0xffff - f)) >> 16;
    b = (unsigned int)(src[rs->pos + 1] * 256 * (int)f) >> 16;
    out[last] = (signed char)((int)(a + b) >> 8);
    rs->prev = src[rs->pos + 1];
    rs->frac += rs->step;
    rs->pos += rs->frac >> 16;
    rs->frac &= 0xffff;
    if (rs->frac >= rs->step) {
        rs->has_last = 1;
        rs->last = src[rs->pos];
    } else {
        rs->has_last = 0;
    }
    rs->primed = 1;
}

/* count_in of the unity step: as many samples in as out. spec R06 T09: it was assembly (orig_entries) */
/* 0x57a1f8 */
int rsmp8m_count_unity(void *rs, int out_frames)
{
    (void)rs;
    return out_frames;
}

/* change the 16.16 step; resets the stream (pos, frac, has_last, primed, carry) when the up/down mode changes and
   installs the matching count_in/proc callbacks in the slots at +0x18/+0x1c. Returns 0.
   spec R06 T09: it was assembly (orig_entries) */
/* 0x57a414 */
int rsmp8m_set_step(void *rsp, unsigned int step)
{
    unsigned char *rs = rsp;
    unsigned int old = *(unsigned int *)(rs + 8);

    if (old >= 0x10000 || step >= 0x10000) {
        if (step != old && (old <= 0x10000 || step <= 0x10000)) {
            rs[0xe] = 0;
            rs[0xf] = 0;
            rs[0x10] = 0;
            *(unsigned int *)(rs + 4) = 0;
            *(unsigned int *)rs = 0;
        }
    }
    *(unsigned int *)(rs + 8) = step;
    if (step < 0x10000) {
        **(void ***)PSLOT_DATA(rs + 0x18) = (void *)(uintptr_t)rsmp8m_get_input_needed;
        **(void ***)PSLOT_DATA(rs + 0x1c) = (void *)(uintptr_t)rsmp8m_resample_block_carry;
    } else if (step == 0x10000) {
        **(void ***)PSLOT_DATA(rs + 0x18) = (void *)(uintptr_t)rsmp8m_count_unity;
        **(void ***)PSLOT_DATA(rs + 0x1c) = (void *)(uintptr_t)rsmp8m_passthrough_store;
    } else {
        **(void ***)PSLOT_DATA(rs + 0x18) = (void *)(uintptr_t)rsmp8m_plan_input_count;
        **(void ***)PSLOT_DATA(rs + 0x1c) = (void *)(uintptr_t)rsmp8m_resample_block;
    }
    return 0;
}

/* initialise the state and register the step callback in slot 0 (+0x14); the slots of count_in and proc
   follow it. Returns 0.
   spec R06 T09: it was assembly (orig_entries) */
/* 0x57a4b8 */
int rsmp8m_init(void *rsp, void **fn_slot0, void **fn_slot1, void **fn_slot2)
{
    unsigned char *rs = rsp;

    *(unsigned int *)rs = 0;
    *(unsigned int *)(rs + 4) = 0;
    rs[0xe] = 0;
    rs[0xd] = 0;
    rs[0xf] = 0;
    rs[0x10] = 1;
    *(void ***)PSLOT_DATA(rs + 0x14) = fn_slot0;
    *(void ***)PSLOT_DATA(rs + 0x18) = fn_slot1;
    *(void ***)PSLOT_DATA(rs + 0x1c) = fn_slot2;
    *fn_slot0 = (void *)(uintptr_t)rsmp8m_set_step;
    return 0;
}

/* stores the mix and set_volume slots at +0x8/+0xc of the state and puts the kernels in them.
   spec R06 T09: it was assembly (MMX) */
/* 0x57a0d0 */
void __cdecl mixs16s_install(void *ctx, void **mix_slot, void **vol_slot)
{
    *(void ***)PSLOT_DATA((char *)ctx + 0x8) = mix_slot;
    *mix_slot = (void *)(uintptr_t)mixs16s_mix;
    *(void ***)PSLOT_DATA((char *)ctx + 0xc) = vol_slot;
    *vol_slot = (void *)(uintptr_t)mixs16s_set_volume;
}

/* volumes as MMX word lanes: left, right, left, right (dwords 0, 1), each (v & 0xff) << 8.
   spec R06 T09: it was assembly (MMX) */
/* 0x57a0f4 */
void __cdecl mixs16s_set_volume(void *ctx, int left, int right)
{
    unsigned int *v = ctx;

    v[0] = v[1] = (unsigned short)MMX_VOLW(left) | (unsigned int)(unsigned short)MMX_VOLW(right) << 16;
}

/* adds n stereo 16-bit frames times the left/right volumes (pmulhw) to n stereo frames of dst, with saturation.
   spec R06 T09: it was assembly (MMX) */
/* 0x57a117 */
void __cdecl mixs16s_mix(void *ctx, int n, short *src, short *dst)
{
    const short *v = (const short *)ctx;
    int c, i;

    c = n;
    if ((c & 7) != 0) {
        c -= 8;
        if (c < 0)
            goto single;
    }
    do {
        for (i = 0; i < 16; i++)
            dst[i] = MMX_PADDSW(dst[i], MMX_PMULHW(v[i & 3], src[i]));
        src += 16;
        dst += 16;
        c -= 8;
    } while (c > 0);
    if (c == 0)
        return;
single:
    c = -(c + 8);
    do {
        dst[0] = MMX_PADDSW(dst[0], MMX_PMULHW(v[0], src[0]));
        dst[1] = MMX_PADDSW(dst[1], MMX_PMULHW(v[1], src[1]));
        src += 2;
        dst += 2;
        c++;
    } while (c < 0);
}
