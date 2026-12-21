/* seg472: sound mixer, linear resampler for signed 16-bit mono (mix_rs_s16m_*). */
#include "nfs4.h"

/* resampler state (16-bit mono) */
typedef struct RsS16m {
    unsigned int pos;           /* 0x00 integer source position */
    unsigned int frac;          /* 0x04 16-bit fraction (high word kept 0) */
    unsigned int step;          /* 0x08 16.16 step per output sample */
    short last;                 /* 0x0c sample kept for the next call (upscale) */
    short prev;                 /* 0x0e last source sample of the previous call */
    unsigned char has_last;     /* 0x10 */
    unsigned char primed;       /* 0x11 */
    signed char carry;          /* 0x12 */
    char pad13;
    DFIELD(void **, slot[3]);    /* 0x14, fn slots of the channel (in the data block: by DPTR, ptr64) */
} RsS16m;

/* original resampling kernel (hand-written asm, stays in the original image) */
typedef int (__cdecl *resamp_lerp_fn)(int count, void *src, void *dst, void *src_pos,
                                      unsigned int *frac, unsigned int step_hi, unsigned int step_lo);
#define resamp_lerp_s16_mono_fn ((resamp_lerp_fn)(uintptr_t)resamp_lerp_s16_mono)

/* number of source samples needed for out_frames output samples (downsampling) */
/* 0x57a8f0 */
int mix_rs_s16m_count_in_down(void *rsp, int out_frames)
{
    RsS16m *rs = rsp;
    int need, n;

    need = (int)(((unsigned int)(out_frames - 1) * rs->step + rs->frac) >> 16) + 1;
    n = need + rs->carry;
    if (rs->primed == 0)
        n++;
    rs->carry = (signed char)((((unsigned int)out_frames * rs->step + rs->frac) >> 16) - need);
    return n;
}

/* same for upsampling (the carry byte of the original is the has_last flag here) */
/* 0x57a940 */
int mix_rs_s16m_count_in_up(void *rsp, int out_frames)
{
    RsS16m *rs = rsp;
    int n;

    n = (int)(((unsigned int)(out_frames - 1) * rs->step + rs->frac) >> 16) + 1;
    if (rs->primed == 0)
        n++;
    return n - (signed char)rs->has_last;
}

/* downsample: 'count' output samples from src into **out */
/* 0x57a96c */
void mix_rs_s16m_proc_down(void *rsp, int count, short *src, short **outp)
{
    RsS16m *rs = rsp;
    short *out;
    unsigned int tmp, f;
    int last, a, b;

    if (rs->primed) {
        src = src - 1;
        *src = rs->prev;
    }
    out = *outp;
    last = count - 1;
    if (last != 0) {
        tmp = rs->frac << 16;
        resamp_lerp_s16_mono_fn(last, src, out, rs, &tmp, rs->step >> 16, rs->step << 16);
        rs->frac = tmp >> 16;
    }
    f = rs->frac;
    a = src[rs->pos];
    out[last] = (short)(((unsigned int)(a * (int)(0xffff - f))) >> 16);
    b = src[rs->pos + 1];
    out[last] = (short)(out[last] + ((f * b) >> 16));
    rs->prev = src[rs->pos + 1];
    rs->frac += rs->step;
    rs->pos += rs->frac >> 16;
    rs->frac &= 0xffff;
    rs->primed = 1;
    rs->pos = rs->carry;    /* the original overwrites pos with the carry byte */
}

/* upsample: 'count' output samples from src into **out */
/* 0x57aa64 */
void mix_rs_s16m_proc_up(void *rsp, int count, short *src, short **outp)
{
    RsS16m *rs = rsp;
    short *out;
    unsigned int tmp, f;
    int last, a, b;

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
        resamp_lerp_s16_mono_fn(last, src, out, rs, &tmp, rs->step >> 16, rs->step << 16);
        rs->frac = tmp >> 16;
    }
    f = rs->frac;
    a = src[rs->pos];
    out[last] = (short)(((unsigned int)(a * (int)(0xffff - f))) >> 16);
    b = src[rs->pos + 1];
    out[last] = (short)(out[last] + ((f * b) >> 16));
    rs->prev = src[rs->pos + 1];
    rs->frac += rs->step;
    rs->pos += rs->frac >> 16;
    rs->frac &= 0xffff;
    if (rs->frac < rs->step) {
        rs->has_last = 0;
        rs->primed = 1;
        return;
    }
    rs->has_last = 1;
    rs->last = src[rs->pos];
    rs->primed = 1;
}

/* initialise the state and register the set_ratio callback in slot 0 */
/* 0x57ac20 */
int mix_rs_s16m_init(void *rsp, void **fn_slot0, void **fn_slot1, void **fn_slot2)
{
    RsS16m *rs = rsp;

    rs->pos = 0;
    rs->frac = 0;
    rs->has_last = 0;
    rs->prev = 0;
    rs->primed = 0;
    rs->carry = 1;
    DPTR(void **, rs->slot[0]) = fn_slot0;
    DPTR(void **, rs->slot[1]) = fn_slot1;
    DPTR(void **, rs->slot[2]) = fn_slot2;
    *DPTR(void **, rs->slot[0]) = (void *)(uintptr_t)mix_rs_s16m_set_ratio;
    return 0;
}

/* count_in of the unity step: as many samples in as out. spec R06 T09: it was assembly (orig_entries) */
/* 0x57a938 */
int mix_rs_s16m_count_unity(void *rs, int out_frames)
{
    (void)rs;
    return out_frames;
}

/* proc of the unity step: the output is the source itself. spec R06 T09: it was assembly (orig_entries) */
/* 0x57aa58 */
void mix_rs_s16m_proc_unity(void *rs, int count, void *src, void **out)
{
    (void)rs; (void)count;
    *out = src;
}

/* change the 16.16 step; resets the stream (pos, frac, has_last, primed, carry) when the up/down mode changes and
   installs the matching count_in/proc callbacks in the slots at +0x18/+0x1c. Returns 0.
   spec R06 T09: it was assembly (orig_entries) */
/* 0x57ab7c */
int mix_rs_s16m_set_ratio(void *rsp, unsigned int step)
{
    unsigned char *rs = rsp;
    unsigned int old = *(unsigned int *)(rs + 8);

    if (old >= 0x10000 || step >= 0x10000) {
        if (step != old && (old <= 0x10000 || step <= 0x10000)) {
            rs[0x10] = 0;
            rs[0x11] = 0;
            rs[0x12] = 0;
            *(unsigned int *)(rs + 4) = 0;
            *(unsigned int *)rs = 0;
        }
    }
    *(unsigned int *)(rs + 8) = step;
    if (step < 0x10000) {
        **(void ***)PSLOT_DATA(rs + 0x18) = (void *)(uintptr_t)mix_rs_s16m_count_in_up;
        **(void ***)PSLOT_DATA(rs + 0x1c) = (void *)(uintptr_t)mix_rs_s16m_proc_up;
    } else if (step == 0x10000) {
        **(void ***)PSLOT_DATA(rs + 0x18) = (void *)(uintptr_t)mix_rs_s16m_count_unity;
        **(void ***)PSLOT_DATA(rs + 0x1c) = (void *)(uintptr_t)mix_rs_s16m_proc_unity;
    } else {
        **(void ***)PSLOT_DATA(rs + 0x18) = (void *)(uintptr_t)mix_rs_s16m_count_in_down;
        **(void ***)PSLOT_DATA(rs + 0x1c) = (void *)(uintptr_t)mix_rs_s16m_proc_down;
    }
    return 0;
}
