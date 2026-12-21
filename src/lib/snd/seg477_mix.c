/* seg477: sound mixer, float stereo accumulation kernels (mix_f32_*), s16 stereo to mono downmix and the
   nearest-neighbour resampler of 32-bit samples (mix_rs_nn32_*), all cdecl.
   spec R06 T09: it was assembly (x87, MMX), now C. */
#include "nfs4.h"
#include "mmx_emu.h"

/* frame by frame from the last one: dst = paddsw(L, R). As the original, n <= 0 still converts one frame, at
   index n - 1. spec R06 T09: it was assembly (MMX) */
/* 0x57b290 */
void __cdecl mix_downmix_s16s_to_s16m(int n, short *src, short *dst)
{
    int c = n;

    do {
        dst[c - 1] = MMX_PADDSW(src[2 * c - 2], src[2 * c - 1]);
    } while (--c > 0);
}

/* f32 volume state: the two gains, then the slots of the accumulator and of set_volume. It lives in a mixer
   channel (g_mx_chans + 0xd90 / + 0xdc4, data block, i686 layout): the pointers through DPTR (ptr64) */
typedef struct MixF32Vol {
    float gain_l, gain_r;       /* 0x00 */
    DFIELD(void **, acc_slot);  /* 0x08 */
    DFIELD(void **, vol_slot);  /* 0x0c */
} MixF32Vol;

/* keeps the slots and puts set_stereo_vol in the volume one; the accumulator comes with the first volume.
   spec R06 T09: it was assembly */
/* 0x57b2c0 */
void __cdecl mix_f32_vol_init(void *ctxp, void **acc_slot, void **vol_slot)
{
    MixF32Vol *ctx = ctxp;

    DPTR(void **, ctx->acc_slot) = acc_slot;
    DPTR(void **, ctx->vol_slot) = vol_slot;
    *vol_slot = (void *)(uintptr_t)mix_f32_set_stereo_vol;
}

/* gains = volume * g_mix_f32_vol_scale; installs the accumulator that fits (0 is silent, 0x7f unity).
   spec R06 T09: it was assembly (x87) */
/* 0x57b2de */
void __cdecl mix_f32_set_stereo_vol(void *ctxp, int left, int right)
{
    MixF32Vol *ctx = ctxp;
    uintptr_t fn;               /* a function pointer (R09b T09: was unsigned int) */

    ctx->gain_l = (float)((double)left * g_mix_f32_vol_scale);
    ctx->gain_r = (float)((double)right * g_mix_f32_vol_scale);
    if (left == 0)
        fn = right == 0 ? (uintptr_t)mix_f32_acc_nop : (uintptr_t)mix_f32_acc_right_scaled;
    else if (right == 0)
        fn = (uintptr_t)mix_f32_acc_left_scaled;
    else if (left == 0x7f)
        fn = right == 0x7f ? (uintptr_t)mix_f32_acc_unity : (uintptr_t)mix_f32_acc_l_unity_r_scaled;
    else if (right == 0x7f)
        fn = (uintptr_t)mix_f32_acc_l_scaled_r_unity;
    else
        fn = (uintptr_t)mix_f32_acc_scaled_lr;
    *DPTR(void **, ctx->acc_slot) = (void *)fn;
}

/* the accumulators: n stereo frames of src added to dst, each channel times its gain or as it is.
   spec R06 T09: it was assembly (x87) */
/* 0x57b36e */
void __cdecl mix_f32_acc_scaled_lr(void *ctxp, int n, float *src, float *dst)
{
    MixF32Vol *ctx = ctxp;
    int k;

    for (k = 0; k < n; k++) {
        dst[2 * k] = src[2 * k] * ctx->gain_l + dst[2 * k];
        dst[2 * k + 1] = src[2 * k + 1] * ctx->gain_r + dst[2 * k + 1];
    }
}

/* 0x57b400 */
void __cdecl mix_f32_acc_unity(void *ctxp, int n, float *src, float *dst)
{
    int k;

    (void)ctxp;
    for (k = 0; k < 2 * n; k++)
        dst[k] = dst[k] + src[k];
}

/* 0x57b471 */
void __cdecl mix_f32_acc_left_scaled(void *ctxp, int n, float *src, float *dst)
{
    MixF32Vol *ctx = ctxp;
    int k;

    for (k = 0; k < n; k++)
        dst[2 * k] = src[2 * k] * ctx->gain_l + dst[2 * k];
}

/* 0x57b4ed */
void __cdecl mix_f32_acc_right_scaled(void *ctxp, int n, float *src, float *dst)
{
    MixF32Vol *ctx = ctxp;
    int k;

    for (k = 0; k < n; k++)
        dst[2 * k + 1] = src[2 * k + 1] * ctx->gain_r + dst[2 * k + 1];
}

/* 0x57b56c */
void __cdecl mix_f32_acc_l_scaled_r_unity(void *ctxp, int n, float *src, float *dst)
{
    MixF32Vol *ctx = ctxp;
    int k;

    for (k = 0; k < n; k++) {
        dst[2 * k] = src[2 * k] * ctx->gain_l + dst[2 * k];
        dst[2 * k + 1] = src[2 * k + 1] + dst[2 * k + 1];
    }
}

/* 0x57b5f3 */
void __cdecl mix_f32_acc_l_unity_r_scaled(void *ctxp, int n, float *src, float *dst)
{
    MixF32Vol *ctx = ctxp;
    int k;

    for (k = 0; k < n; k++) {
        dst[2 * k] = src[2 * k] + dst[2 * k];
        dst[2 * k + 1] = src[2 * k + 1] * ctx->gain_r + dst[2 * k + 1];
    }
}

/* 0x57b67b */
void __cdecl mix_f32_acc_nop(void *ctxp, int n, float *src, float *dst)
{
    (void)ctxp; (void)n; (void)src; (void)dst;
}

/* nearest-neighbour resampler of 32-bit samples; it lives in a mixer channel (g_mx_chans + 0xd64, data block, i686
   layout): the slots through DPTR (ptr64) */
typedef struct RsNn32 {
    unsigned int frac;          /* 0x00 16-bit fraction of the source position */
    int step;                   /* 0x04 16.16 */
    unsigned int last;          /* 0x08 sample repeated at the start of the next call (has_last) */
    int has_last;               /* 0x0c */
    DFIELD(void **, slot[3]);   /* 0x10 set_step, count_in, proc */
} RsNn32;

/* 0x57b680 */
int __cdecl mix_rs_nn32_init(void *rsp, void **s0, void **s1, void **s2)
{
    RsNn32 *rs = rsp;

    rs->frac = 0;
    rs->has_last = 0;
    *s0 = (void *)(uintptr_t)mix_rs_nn32_set_step;
    DPTR(void **, rs->slot[0]) = s0;
    *s1 = (void *)(uintptr_t)mix_rs_nn32_count_in;
    DPTR(void **, rs->slot[1]) = s1;
    *s2 = (void *)(uintptr_t)mix_rs_nn32_proc;
    DPTR(void **, rs->slot[2]) = s2;
    return 0;
}

/* 0x57b6c0 */
int __cdecl mix_rs_nn32_set_step(void *rsp, int step)
{
    ((RsNn32 *)rsp)->step = step;
    return 0;
}

/* source samples needed for n output samples */
/* 0x57b6d5 */
int __cdecl mix_rs_nn32_count_in(void *rsp, int n)
{
    RsNn32 *rs = rsp;

    if (rs->step < 0x10000)
        return (int)(((unsigned int)rs->step * (unsigned int)(n - 1) + rs->frac) >> 16) + 1 - rs->has_last;
    if (rs->step > 0x10000)
        return (int)(((unsigned int)rs->step * (unsigned int)n + rs->frac) >> 16) - rs->has_last;
    return n;
}

/* n output samples into *outp (step 1.0: *outp = src). As the original: the sample index runs on 32 bits from
   src rounded down to 4 bytes; with has_last the kept sample is repeated until the index leaves 0 (and the index
   starts over at 0); at least one sample goes out; has_last is set again only for a step <= 0.
   spec R06 T09: it was assembly */
/* 0x57b71b */
void __cdecl mix_rs_nn32_proc(void *rsp, int n, void *src, unsigned int **outp)
{
    RsNn32 *rs = rsp;
    unsigned int *d = *outp, *end = *outp + n;
    unsigned int pos = rs->frac << 16, fstep = (unsigned int)rs->step << 16, istep = (unsigned int)rs->step >> 16;
    unsigned int idx, old;
    const unsigned char *base = (const unsigned char *)((size_t)src & ~(size_t)3);

    if (rs->step == 0x10000) {
        *outp = src;
        return;
    }
    g_mix_nn32_last = rs->last;
    if (rs->has_last == 1) {
        idx = 0;
        do {
            *d++ = g_mix_nn32_last;
            old = pos;
            pos += fstep;
            idx += istep + (pos < old);
        } while (idx == 0);
    }
    idx = 0;
    do {
        *d++ = *(const unsigned int *)(base + (size_t)idx * 4);
        old = pos;
        pos += fstep;
        idx += istep + (pos < old);
    } while (d < end);
    rs->frac = pos >> 16;
    if ((int)istep < rs->step) {
        rs->has_last = 0;
    } else {
        rs->has_last = 1;
        rs->last = d[-1];
    }
}
