/* seg471: sound mixer, linear resampler for signed 8-bit stereo (rsmp8s_*), cdecl. */
#include "nfs4.h"

/* resampler state (8-bit stereo) */
typedef struct RsS8s {
    unsigned int pos;           /* 0x00 integer source position (frames) */
    unsigned int frac;          /* 0x04 16-bit fraction (high word kept 0) */
    unsigned int step;          /* 0x08 16.16 step per output frame */
    signed char last[2];        /* 0x0c L, R kept for the next call (upscale) */
    signed char prev[2];        /* 0x0e L, R: last source frame of the previous call */
    unsigned char has_last;     /* 0x10 */
    unsigned char primed;       /* 0x11 */
    signed char carry;          /* 0x12 */
} RsS8s;

/* original resampling kernel (hand-written asm, stays in the original image) */
typedef void (__cdecl *resamp_lerp_fn)(int count, void *src, void *dst, void *src_pos,
                                       unsigned int *frac, unsigned int step_hi, unsigned int step_lo);
#define resamp_lerp_s8_stereo_fn ((resamp_lerp_fn)(uintptr_t)resamp_lerp_s8_stereo)

/* source frames needed for out_frames output frames (downsampling); stores the carry */
/* 0x57a500 */
int rsmp8s_plan_input_count(void *rsp, int out_frames)
{
    RsS8s *rs = rsp;
    int need, n;

    need = (int)(((unsigned int)(out_frames - 1) * rs->step + rs->frac) >> 16) + 1;
    n = need + rs->carry;
    if (rs->primed == 0)
        n++;
    rs->carry = (signed char)((((unsigned int)out_frames * rs->step + rs->frac) >> 16) - need);
    return n;
}

/* same for upsampling (the has_last flag acts as the carry here) */
/* 0x57a550 */
int rsmp8s_get_input_needed(void *rsp, int out_frames)
{
    RsS8s *rs = rsp;
    int n;

    n = (int)(((unsigned int)(out_frames - 1) * rs->step + rs->frac) >> 16) + 1;
    if (rs->primed == 0)
        n++;
    return n - rs->has_last;
}

/* interpolated stereo frame #pos of src (a = L/R of frame pos, b = of pos + 1) into o[0], o[1] */
static void lerp_last(RsS8s *rs, signed char *src, signed char *o, unsigned int f)
{
    unsigned int a, b;

    a = (unsigned int)(src[rs->pos * 2] * 256 * (int)(0xffff - f)) >> 16;
    b = (unsigned int)(src[rs->pos * 2 + 2] * 256 * (int)f) >> 16;
    o[0] = (signed char)((int)(a + b) >> 8);
    a = (unsigned int)(src[rs->pos * 2 + 1] * 256 * (int)(0xffff - f)) >> 16;
    b = (unsigned int)(src[rs->pos * 2 + 3] * 256 * (int)f) >> 16;
    o[1] = (signed char)((int)(a + b) >> 8);
}

/* 'count' output frames from src into **out; the last one is computed here, the rest by the asm kernel */
/* 0x57a57c */
void rsmp8s_resample_block(void *rsp, int count, signed char *src, signed char **outp)
{
    RsS8s *rs = rsp;
    signed char *out;
    unsigned int tmp;
    int last;

    if (rs->primed) {
        src = src - 1;
        *src = rs->prev[1];
        src = src - 1;
        *src = rs->prev[0];
    }
    out = *outp;
    last = count - 1;
    if (last != 0) {
        tmp = rs->frac << 16;
        resamp_lerp_s8_stereo_fn(last, src, out, rs, &tmp, rs->step >> 16, rs->step << 16);
        rs->frac = tmp >> 16;
    }
    lerp_last(rs, src, out + last * 2, rs->frac);
    rs->prev[0] = src[rs->pos * 2 + 2];
    rs->prev[1] = src[rs->pos * 2 + 3];
    rs->frac += rs->step;
    rs->pos += rs->frac >> 16;
    rs->frac &= 0xffff;
    rs->primed = 1;
    rs->pos = rs->carry;                /* original quirk: pos is overwritten with the carry byte */
}

/* like rsmp8s_resample_block but also primes the last frame when the fraction wraps */
/* 0x57a6b0 */
void rsmp8s_resample_block_carry(void *rsp, int count, signed char *src, signed char **outp)
{
    RsS8s *rs = rsp;
    signed char *out;
    unsigned int tmp;
    int last;

    if (rs->primed) {
        src = src - 1;
        *src = rs->prev[1];
        src = src - 1;
        *src = rs->prev[0];
    }
    if (rs->has_last) {
        src = src - 1;
        *src = rs->last[1];
        src = src - 1;
        *src = rs->last[0];
    }
    rs->pos = 0;
    out = *outp;
    last = count - 1;
    if (last != 0) {
        tmp = rs->frac << 16;
        resamp_lerp_s8_stereo_fn(last, src, out, rs, &tmp, rs->step >> 16, rs->step << 16);
        rs->frac = tmp >> 16;
    }
    lerp_last(rs, src, out + last * 2, rs->frac);
    rs->prev[0] = src[rs->pos * 2 + 2];
    rs->prev[1] = src[rs->pos * 2 + 3];
    rs->frac += rs->step;
    rs->pos += rs->frac >> 16;
    rs->frac &= 0xffff;
    if (rs->frac >= rs->step) {
        rs->has_last = 1;
        rs->last[0] = src[rs->pos * 2];
        rs->last[1] = src[rs->pos * 2 + 1];
    } else {
        rs->has_last = 0;
    }
    rs->primed = 1;
}

/* count_in of the unity step: as many frames in as out. spec R06 T09: it was assembly (orig_entries) */
/* 0x57a548 */
int rsmp8s_count_unity(void *rs, int out_frames)
{
    (void)rs;
    return out_frames;
}

/* proc of the unity step: the output is the source itself. spec R06 T09: it was assembly (orig_entries) */
/* 0x57a6a4 */
void rsmp8s_proc_unity(void *rs, int count, void *src, void **out)
{
    (void)rs; (void)count;
    *out = src;
}

/* change the 16.16 step; resets the stream (pos, frac, has_last, primed, carry) when the up/down mode changes and
   installs the matching count_in/proc callbacks in the slots at +0x18/+0x1c. Returns 0.
   spec R06 T09: it was assembly (orig_entries) */
/* 0x57a808 */
int rsmp8s_set_step(void *rsp, unsigned int step)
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
        **(void ***)PSLOT_DATA(rs + 0x18) = (void *)(uintptr_t)rsmp8s_get_input_needed;
        **(void ***)PSLOT_DATA(rs + 0x1c) = (void *)(uintptr_t)rsmp8s_resample_block_carry;
    } else if (step == 0x10000) {
        **(void ***)PSLOT_DATA(rs + 0x18) = (void *)(uintptr_t)rsmp8s_count_unity;
        **(void ***)PSLOT_DATA(rs + 0x1c) = (void *)(uintptr_t)rsmp8s_proc_unity;
    } else {
        **(void ***)PSLOT_DATA(rs + 0x18) = (void *)(uintptr_t)rsmp8s_plan_input_count;
        **(void ***)PSLOT_DATA(rs + 0x1c) = (void *)(uintptr_t)rsmp8s_resample_block;
    }
    return 0;
}

/* initialise the state and register the step callback in slot 0 (+0x14); the slots of count_in and proc
   follow it. Returns 0.
   spec R06 T09: it was assembly (orig_entries) */
/* 0x57a8ac */
int rsmp8s_init(void *rsp, void **fn_slot0, void **fn_slot1, void **fn_slot2)
{
    unsigned char *rs = rsp;

    *(unsigned int *)rs = 0;
    *(unsigned int *)(rs + 4) = 0;
    rs[0x10] = 0;
    rs[0x11] = 0;
    rs[0x12] = 0;
    *(void ***)PSLOT_DATA(rs + 0x14) = fn_slot0;
    *(void ***)PSLOT_DATA(rs + 0x18) = fn_slot1;
    *(void ***)PSLOT_DATA(rs + 0x1c) = fn_slot2;
    *fn_slot0 = (void *)(uintptr_t)rsmp8s_set_step;
    return 0;
}
