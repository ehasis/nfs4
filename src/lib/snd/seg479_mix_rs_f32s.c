/* seg479: sound mixer, linear resampler for 32-bit float stereo (mix_rs_f32s_*). */
#include "nfs4.h"

/* float copy through the x87 stack (fld/fstp: quiets signalling NaNs), as the original does where it
   copies saved samples; plain C float copies may turn into integer moves */

/* resampler state (float stereo) */
typedef struct RsF32s {
    unsigned int pos;           /* 0x00 integer source position */
    unsigned int frac;          /* 0x04 16-bit fraction (high word kept 0) */
    unsigned int step;          /* 0x08 16.16 step per output frame */
    float last_l, last_r;       /* 0x0c frame kept for the next call (upscale) */
    float prev_l, prev_r;       /* 0x14 last source frame of the previous call */
    unsigned char has_last;     /* 0x1c */
    unsigned char primed;       /* 0x1d */
    signed char carry;          /* 0x1e */
    char pad1f;
    DFIELD(void **, slot[3]);    /* 0x20, fn slots of the channel (in the data block: by DPTR, ptr64) */
} RsF32s;

typedef int (__cdecl *resamp_lerp_fn)(int count, void *src, void *dst, void *src_pos,
                                      unsigned int *frac, unsigned int step_hi, unsigned int step_lo);
#define resamp_lerp_f32_stereo_fn ((resamp_lerp_fn)(uintptr_t)resamp_lerp_f32_stereo)

/* 0x57b950 */
int mix_rs_f32s_count_in_down(void *rsp, int out_frames)
{
    RsF32s *rs = rsp;
    int need, n;

    need = (int)(((unsigned int)(out_frames - 1) * rs->step + rs->frac) >> 16) + 1;
    n = need + rs->carry;
    if (rs->primed == 0)
        n++;
    rs->carry = (signed char)((((unsigned int)out_frames * rs->step + rs->frac) >> 16) - need);
    return n;
}

/* 0x57b9a0 */
int mix_rs_f32s_count_in_up(void *rsp, int out_frames)
{
    RsF32s *rs = rsp;
    int n;

    n = (int)(((unsigned int)(out_frames - 1) * rs->step + rs->frac) >> 16) + 1;
    if (rs->primed == 0)
        n++;
    return n - (signed char)rs->has_last;
}

/* 0x57b9cc */
void mix_rs_f32s_proc_down(void *rsp, int count, float *src, float **outp)
{
    RsF32s *rs = rsp;
    float *out;
    unsigned int tmp;
    int last;
    CC_F32 double a, b;

    if (rs->primed) {
        src = src - 1;
        *(unsigned int *)src = *(unsigned int *)&rs->prev_r;
        src = src - 1;
        *(unsigned int *)src = *(unsigned int *)&rs->prev_l;
    }
    out = *outp;
    last = count - 1;
    if (last > 0) {
        tmp = rs->frac << 16;
        resamp_lerp_f32_stereo_fn(last, src, out, rs, &tmp, rs->step >> 16, rs->step << 16);
        rs->frac = tmp >> 16;
    }
    a = (double)rs->frac * DAT_005ab41c;     /* 1/65536 */
    b = 1.0 - a;
    out[last * 2] = src[rs->pos * 2] * b + src[rs->pos * 2 + 2] * a;
    out[last * 2 + 1] = src[rs->pos * 2 + 1] * b + src[rs->pos * 2 + 3] * a;
    cc_fcopy(&rs->prev_l, &src[rs->pos * 2 + 2]);
    cc_fcopy(&rs->prev_r, &src[rs->pos * 2 + 3]);
    rs->frac += rs->step;
    rs->pos += rs->frac >> 16;
    rs->frac &= 0xffff;
    rs->primed = 1;
    rs->pos = rs->carry;    /* the original overwrites pos with the carry byte */
}

/* 0x57bae0 */
void mix_rs_f32s_proc_up(void *rsp, int count, float *src, float **outp)
{
    RsF32s *rs = rsp;
    float *out;
    unsigned int tmp;
    int last;
    CC_F32 double a, b;

    if (rs->primed) {
        src = src - 1;
        *(unsigned int *)src = *(unsigned int *)&rs->prev_r;
        src = src - 1;
        *(unsigned int *)src = *(unsigned int *)&rs->prev_l;
    }
    if (rs->has_last) {
        *(unsigned int *)(src - 1) = *(unsigned int *)&rs->last_r;
        src = src - 1;
        *(unsigned int *)(src - 1) = *(unsigned int *)&rs->last_l;
        src = src - 1;
    }
    rs->pos = 0;
    out = *outp;
    last = count - 1;
    if (last > 0) {
        tmp = rs->frac << 16;
        resamp_lerp_f32_stereo_fn(last, src, out, rs, &tmp, rs->step >> 16, rs->step << 16);
        rs->frac = tmp >> 16;
    }
    a = (double)rs->frac * DAT_005ab424;     /* 1/65536 */
    b = 1.0 - a;
    out[last * 2] = src[rs->pos * 2] * b + src[rs->pos * 2 + 2] * a;
    out[last * 2 + 1] = src[rs->pos * 2 + 1] * b + src[rs->pos * 2 + 3] * a;
    cc_fcopy(&rs->prev_l, &src[rs->pos * 2 + 2]);
    cc_fcopy(&rs->prev_r, &src[rs->pos * 2 + 3]);
    rs->frac += rs->step;
    rs->pos += rs->frac >> 16;
    rs->frac &= 0xffff;
    if (rs->frac < rs->step) {
        rs->has_last = 0;
        rs->primed = 1;
        return;
    }
    rs->has_last = 1;
    cc_fcopy(&rs->last_l, &src[rs->pos * 2]);
    *(unsigned int *)&rs->last_r = *(unsigned int *)&src[rs->pos * 2 + 1];
    rs->primed = 1;
}

/* 0x57bcc0 */
int mix_rs_f32s_init(void *rsp, void **fn_slot0, void **fn_slot1, void **fn_slot2)
{
    RsF32s *rs = rsp;

    rs->pos = 0;
    rs->frac = 0;
    rs->has_last = 0;
    rs->primed = 0;
    rs->carry = 0;
    DPTR(void **, rs->slot[0]) = fn_slot0;
    DPTR(void **, rs->slot[1]) = fn_slot1;
    DPTR(void **, rs->slot[2]) = fn_slot2;
    *DPTR(void **, rs->slot[0]) = (void *)(uintptr_t)mix_rs_f32s_set_ratio;
    return 0;
}

/* count_in of the unity step: as many frames in as out. spec R06 T09: it was assembly (orig_entries) */
/* 0x57b998 */
int mix_rs_f32s_count_unity(void *rs, int out_frames)
{
    (void)rs;
    return out_frames;
}

/* proc of the unity step: the output is the source itself. spec R06 T09: it was assembly (orig_entries) */
/* 0x57bad4 */
void mix_rs_f32s_proc_unity(void *rs, int count, void *src, void **out)
{
    (void)rs; (void)count;
    *out = src;
}

/* change the 16.16 step; resets the stream (pos, frac, has_last, primed, carry) when the up/down mode changes and
   installs the matching count_in/proc callbacks in the slots at +0x24/+0x28. Returns 0.
   spec R06 T09: it was assembly (orig_entries) */
/* 0x57bc1c */
int mix_rs_f32s_set_ratio(void *rsp, unsigned int step)
{
    unsigned char *rs = rsp;
    unsigned int old = *(unsigned int *)(rs + 8);

    if (old >= 0x10000 || step >= 0x10000) {
        if (step != old && (old <= 0x10000 || step <= 0x10000)) {
            rs[0x1c] = 0;
            rs[0x1d] = 0;
            rs[0x1e] = 0;
            *(unsigned int *)(rs + 4) = 0;
            *(unsigned int *)rs = 0;
        }
    }
    *(unsigned int *)(rs + 8) = step;
    if (step < 0x10000) {
        **(void ***)PSLOT_DATA(rs + 0x24) = (void *)(uintptr_t)mix_rs_f32s_count_in_up;
        **(void ***)PSLOT_DATA(rs + 0x28) = (void *)(uintptr_t)mix_rs_f32s_proc_up;
    } else if (step == 0x10000) {
        **(void ***)PSLOT_DATA(rs + 0x24) = (void *)(uintptr_t)mix_rs_f32s_count_unity;
        **(void ***)PSLOT_DATA(rs + 0x28) = (void *)(uintptr_t)mix_rs_f32s_proc_unity;
    } else {
        **(void ***)PSLOT_DATA(rs + 0x24) = (void *)(uintptr_t)mix_rs_f32s_count_in_down;
        **(void ***)PSLOT_DATA(rs + 0x28) = (void *)(uintptr_t)mix_rs_f32s_proc_down;
    }
    return 0;
}
