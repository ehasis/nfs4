/* seg473: sound mixer, linear resampler for signed 16-bit stereo (mix_rs_s16s_*). */
#include "nfs4.h"

/* resampler state (16-bit stereo) */
typedef struct RsS16s {
    unsigned int pos;           /* 0x00 integer source position */
    unsigned int frac;          /* 0x04 16-bit fraction (high word kept 0) */
    unsigned int step;          /* 0x08 16.16 step per output frame */
    short last_l, last_r;       /* 0x0c frame kept for the next call (upscale) */
    short prev_l, prev_r;       /* 0x10 last source frame of the previous call */
    unsigned char has_last;     /* 0x14 */
    unsigned char primed;       /* 0x15 */
    signed char carry;          /* 0x16 */
    char pad17;
    DFIELD(void **, slot[3]);    /* 0x18, fn slots of the channel (in the data block: by DPTR, ptr64) */
} RsS16s;

typedef int (__cdecl *resamp_lerp_fn)(int count, void *src, void *dst, void *src_pos,
                                      unsigned int *frac, unsigned int step_hi, unsigned int step_lo);
#define resamp_lerp_s16_stereo_fn ((resamp_lerp_fn)(uintptr_t)resamp_lerp_s16_stereo)

/* 0x57ac70 */
int mix_rs_s16s_count_in_down(void *rsp, int out_frames)
{
    RsS16s *rs = rsp;
    int need, n;

    need = (int)(((unsigned int)(out_frames - 1) * rs->step + rs->frac) >> 16) + 1;
    n = need + rs->carry;
    if (rs->primed == 0)
        n++;
    rs->carry = (signed char)((((unsigned int)out_frames * rs->step + rs->frac) >> 16) - need);
    return n;
}

/* 0x57acc0 */
int mix_rs_s16s_count_in_up(void *rsp, int out_frames)
{
    RsS16s *rs = rsp;
    int n;

    n = (int)(((unsigned int)(out_frames - 1) * rs->step + rs->frac) >> 16) + 1;
    if (rs->primed == 0)
        n++;
    return n - (signed char)rs->has_last;
}

/* last output frame by linear interpolation between source frames pos and pos+1;
   src is an array of stereo frames (2 shorts) */
static void s16s_last_frame(RsS16s *rs, short *src, short *dst)
{
    unsigned int f = rs->frac;
    short *s = src + rs->pos * 2;
    int v;

    dst[0] = (short)(((unsigned int)(s[0] * (int)(0xffff - f))) >> 16);
    v = s[2];
    dst[0] = (short)(dst[0] + ((f * v) >> 16));
    dst[1] = (short)(((unsigned int)(s[1] * (int)(0xffff - rs->frac))) >> 16);
    v = s[3];
    dst[1] = (short)(dst[1] + ((rs->frac * v) >> 16));
    rs->prev_l = s[2];
    rs->prev_r = s[3];
}

/* 0x57acec */
void mix_rs_s16s_proc_down(void *rsp, int count, short *src, short **outp)
{
    RsS16s *rs = rsp;
    short *out;
    unsigned int tmp;
    int last;

    if (rs->primed) {
        src = src - 1;
        *src = rs->prev_r;
        src = src - 1;
        *src = rs->prev_l;
    }
    out = *outp;
    last = count - 1;
    if (last != 0) {
        tmp = rs->frac << 16;
        resamp_lerp_s16_stereo_fn(last, src, out, rs, &tmp, rs->step >> 16, rs->step << 16);
        rs->frac = tmp >> 16;
    }
    s16s_last_frame(rs, src, out + last * 2);
    rs->frac += rs->step;
    rs->pos += rs->frac >> 16;
    rs->frac &= 0xffff;
    rs->primed = 1;
    rs->pos = rs->carry;    /* the original overwrites pos with the carry byte */
}

/* ratio 1.0: the output is the source itself */
/* 0x57ae30 */
void mix_rs_s16s_proc_unity(void *rs, int count, void *src, void **out)
{
    (void)rs; (void)count;
    *out = src;
}

/* 0x57ae3c */
void mix_rs_s16s_proc_up(void *rsp, int count, short *src, short **outp)
{
    RsS16s *rs = rsp;
    short *out;
    unsigned int tmp;
    int last;

    if (rs->primed) {
        src = src - 1;
        *src = rs->prev_r;
        src = src - 1;
        *src = rs->prev_l;
    }
    if (rs->has_last) {
        src = src - 1;
        *src = rs->last_r;
        src = src - 1;
        *src = rs->last_l;
    }
    rs->pos = 0;
    out = *outp;
    last = count - 1;
    if (last != 0) {
        tmp = rs->frac << 16;
        resamp_lerp_s16_stereo_fn(last, src, out, rs, &tmp, rs->step >> 16, rs->step << 16);
        rs->frac = tmp >> 16;
    }
    s16s_last_frame(rs, src, out + last * 2);
    rs->frac += rs->step;
    rs->pos += rs->frac >> 16;
    rs->frac &= 0xffff;
    if (rs->frac < rs->step) {
        rs->has_last = 0;
        rs->primed = 1;
        return;
    }
    rs->has_last = 1;
    rs->last_l = src[rs->pos * 2];
    rs->last_r = src[rs->pos * 2 + 1];
    rs->primed = 1;
}

/* change the 16.16 step; resets the stream when the up/down mode changes and installs the
   matching count_in/proc callbacks (0x57acb8 / 0x57ae30 are the unity ones) */
/* 0x57afc0 */
int mix_rs_s16s_set_ratio(void *rsp, unsigned int step)
{
    RsS16s *rs = rsp;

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
        *DPTR(void **, rs->slot[1]) = (void *)(uintptr_t)mix_rs_s16s_count_in_up;
        *DPTR(void **, rs->slot[2]) = (void *)(uintptr_t)mix_rs_s16s_proc_up;
        return 0;
    }
    if (step == 0x10000) {
        *DPTR(void **, rs->slot[1]) = (void *)(uintptr_t)mix_rs_s16s_count_unity;
        *DPTR(void **, rs->slot[2]) = (void *)(uintptr_t)mix_rs_s16s_proc_unity;
        return 0;
    }
    *DPTR(void **, rs->slot[1]) = (void *)(uintptr_t)mix_rs_s16s_count_in_down;
    *DPTR(void **, rs->slot[2]) = (void *)(uintptr_t)mix_rs_s16s_proc_down;
    return 0;
}

/* count_in of the unity step: as many frames in as out. spec R06 T09: it was assembly (orig_entries) */
/* 0x57acb8 */
int mix_rs_s16s_count_unity(void *rs, int out_frames)
{
    (void)rs;
    return out_frames;
}

/* initialise the state and register the step callback in slot 0 (+0x18); the slots of count_in and proc
   follow it. Returns 0.
   spec R06 T09: it was assembly (orig_entries) */
/* 0x57b064 */
int mix_rs_s16s_init(void *rsp, void **fn_slot0, void **fn_slot1, void **fn_slot2)
{
    unsigned char *rs = rsp;

    *(unsigned int *)rs = 0;
    *(unsigned int *)(rs + 4) = 0;
    rs[0x14] = 0;
    rs[0x15] = 0;
    rs[0x16] = 0;
    *(void ***)PSLOT_DATA(rs + 0x18) = fn_slot0;
    *(void ***)PSLOT_DATA(rs + 0x1c) = fn_slot1;
    *(void ***)PSLOT_DATA(rs + 0x20) = fn_slot2;
    *fn_slot0 = (void *)(uintptr_t)mix_rs_s16s_set_ratio;
    return 0;
}
