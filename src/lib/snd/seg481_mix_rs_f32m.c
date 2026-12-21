/* seg481: sound mixer, linear resampler for 32-bit float mono (mix_rs_f32m_*). */
#include "nfs4.h"

/* float copy through the x87 stack (fld/fstp: quiets signalling NaNs), as the original does where it
   copies saved samples; plain C float copies may turn into integer moves */

/* resampler state (float mono) */
typedef struct RsF32m {
    unsigned int pos;           /* 0x00 integer source position */
    unsigned int frac;          /* 0x04 16-bit fraction (high word kept 0) */
    unsigned int step;          /* 0x08 16.16 step per output sample */
    float last;                 /* 0x0c sample kept for the next call (upscale) */
    float prev;                 /* 0x10 last source sample of the previous call */
    unsigned char has_last;     /* 0x14 */
    unsigned char primed;       /* 0x15 */
    signed char carry;          /* 0x16 */
    char pad17;
    DFIELD(void **, slot[3]);    /* 0x18, fn slots of the channel (in the data block: by DPTR, ptr64) */
} RsF32m;

typedef int (__cdecl *resamp_lerp_fn)(int count, void *src, void *dst, void *src_pos,
                                      unsigned int *frac, unsigned int step_hi, unsigned int step_lo);
#define resamp_lerp_f32_mono_fn ((resamp_lerp_fn)(uintptr_t)resamp_lerp_f32_mono)

/* 0x57bd80 */
int mix_rs_f32m_count_in_down(void *rsp, int out_frames)
{
    RsF32m *rs = rsp;
    int need, n;

    need = (int)(((unsigned int)(out_frames - 1) * rs->step + rs->frac) >> 16) + 1;
    n = need + rs->carry;
    if (rs->primed == 0)
        n++;
    rs->carry = (signed char)((((unsigned int)out_frames * rs->step + rs->frac) >> 16) - need);
    return n;
}

/* 0x57bdd0 */
int mix_rs_f32m_count_in_up(void *rsp, int out_frames)
{
    RsF32m *rs = rsp;
    int n;

    n = (int)(((unsigned int)(out_frames - 1) * rs->step + rs->frac) >> 16) + 1;
    if (rs->primed == 0)
        n++;
    return n - (signed char)rs->has_last;
}

/* 0x57bdfc */
void mix_rs_f32m_proc_down(void *rsp, int count, float *src, float **outp)
{
    RsF32m *rs = rsp;
    float *out;
    unsigned int tmp;
    int last;
    CC_F32 double a, b;

    if (rs->primed) {
        src = src - 1;
        *(unsigned int *)src = *(unsigned int *)&rs->prev;
    }
    out = *outp;
    last = count - 1;
    if (last > 0) {
        tmp = rs->frac << 16;
        resamp_lerp_f32_mono_fn(last, src, out, rs, &tmp, rs->step >> 16, rs->step << 16);
        rs->frac = tmp >> 16;
    }
    a = (double)rs->frac * DAT_005ab434;     /* 1/65536 */
    b = 1.0 - a;
    out[last] = src[rs->pos + 1] * a + src[rs->pos] * b;
    cc_fcopy(&rs->prev, &src[rs->pos + 1]);
    rs->frac += rs->step;
    rs->pos += rs->frac >> 16;
    rs->frac &= 0xffff;
    rs->primed = 1;
    rs->pos = rs->carry;    /* the original overwrites pos with the carry byte */
}

/* ratio 1.0: the output is the source itself */
/* 0x57bed0 */
void mix_rs_f32m_proc_unity(void *rs, int count, void *src, void **out)
{
    (void)rs; (void)count;
    *out = src;
}

/* 0x57bedc */
void mix_rs_f32m_proc_up(void *rsp, int count, float *src, float **outp)
{
    RsF32m *rs = rsp;
    float *out;
    unsigned int tmp;
    int last;
    CC_F32 double a, b;

    if (rs->primed) {
        src = src - 1;
        *(unsigned int *)src = *(unsigned int *)&rs->prev;
    }
    if (rs->has_last) {
        *(unsigned int *)(src - 1) = *(unsigned int *)&rs->last;
        src = src - 1;
    }
    rs->pos = 0;
    out = *outp;
    last = count - 1;
    if (last != 0) {
        tmp = rs->frac << 16;
        resamp_lerp_f32_mono_fn(last, src, out, rs, &tmp, rs->step >> 16, rs->step << 16);
        rs->frac = tmp >> 16;
    }
    a = (double)rs->frac * DAT_005ab43c;     /* 1/65536 */
    b = 1.0 - a;
    out[last] = src[rs->pos + 1] * a + src[rs->pos] * b;
    cc_fcopy(&rs->prev, &src[rs->pos + 1]);
    rs->frac += rs->step;
    rs->pos += rs->frac >> 16;
    rs->frac &= 0xffff;
    if (rs->frac < rs->step) {
        rs->has_last = 0;
        rs->primed = 1;
        return;
    }
    rs->has_last = 1;
    *(unsigned int *)&rs->last = *(unsigned int *)&src[rs->pos];
    rs->primed = 1;
}

/* change the 16.16 step; resets the stream when the up/down mode changes and installs the
   matching count_in/proc callbacks (0x57bdc8 / 0x57bed0 are the unity ones) */
/* 0x57bfe0 */
int mix_rs_f32m_set_ratio(void *rsp, unsigned int step)
{
    RsF32m *rs = rsp;

    if (rs->step >= 0x10000 || step >= 0x10000) {
        if (step != rs->step && (rs->step <= 0x10000 || step <= 0x10000)) {
            rs->has_last = 0;
            rs->primed = 0;
            rs->carry = 0;
            rs->frac = 0;
            rs->pos = 0;
        }
    }
    rs->step = step;
    if (step < 0x10000) {
        *DPTR(void **, rs->slot[1]) = (void *)(uintptr_t)mix_rs_f32m_count_in_up;
        *DPTR(void **, rs->slot[2]) = (void *)(uintptr_t)mix_rs_f32m_proc_up;
        return 0;
    }
    if (step == 0x10000) {
        *DPTR(void **, rs->slot[1]) = (void *)(uintptr_t)mix_rs_f32m_count_unity;
        *DPTR(void **, rs->slot[2]) = (void *)(uintptr_t)mix_rs_f32m_proc_unity;
        return 0;
    }
    *DPTR(void **, rs->slot[1]) = (void *)(uintptr_t)mix_rs_f32m_count_in_down;
    *DPTR(void **, rs->slot[2]) = (void *)(uintptr_t)mix_rs_f32m_proc_down;
    return 0;
}

/* count_in of the unity step: as many samples in as out. spec R06 T09: it was assembly (orig_entries) */
/* 0x57bdc8 */
int mix_rs_f32m_count_unity(void *rs, int out_frames)
{
    (void)rs;
    return out_frames;
}

/* initialise the state and register the step callback in slot 0 (+0x18); the slots of count_in and proc
   follow it. Returns 0.
   spec R06 T09: it was assembly (orig_entries) */
/* 0x57c084 */
int mix_rs_f32m_init(void *rsp, void **fn_slot0, void **fn_slot1, void **fn_slot2)
{
    unsigned char *rs = rsp;

    *(unsigned int *)rs = 0;
    *(unsigned int *)(rs + 4) = 0;
    rs[0x14] = 0;
    *(unsigned int *)(rs + 0x10) = 0;
    rs[0x15] = 0;
    rs[0x16] = 1;
    *(void ***)PSLOT_DATA(rs + 0x18) = fn_slot0;
    *(void ***)PSLOT_DATA(rs + 0x1c) = fn_slot1;
    *(void ***)PSLOT_DATA(rs + 0x20) = fn_slot2;
    *fn_slot0 = (void *)(uintptr_t)mix_rs_f32m_set_ratio;
    return 0;
}
