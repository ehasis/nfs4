/* seg386: mixer mono mix kernels: gains and the 7 accumulators of a mono float source into a stereo float mix
   buffer, all cdecl. spec R06 T09: it was assembly (x87), now C. */
#include "nfs4.h"

/* mono volume state: the two gains, then the slots of the accumulator and of set_gains. It lives in a mixer
   channel (g_mx_chans + 0xd90 / + 0xdc4, data block, i686 layout: the two pointers in the mirror) or on the stack
   (seg242 snd_fx_pre_out, void *ctx[18]). So the pointers go through PSLOT (the mirror for the block, the block of
   the type past the gains elsewhere: 0x10 / 0x18, inside the 144 bytes of ctx) */
typedef struct MixMonoVol {
    float gain_l, gain_r;       /* 0x00 */
    DFIELD(void **, acc_slot);  /* 0x08 */
    DFIELD(void **, vol_slot);  /* 0x0c */
} MixMonoVol;
#define MV_ACC(ctx)     (*(void ***)PSLOT(MixMonoVolT, ctx, 0x8))     /* type MixMonoVolT of ptr64.tsv (R09b T11) */
#define MV_VOL(ctx)     (*(void ***)PSLOT(MixMonoVolT, ctx, 0xc))

/* keeps the slots and puts set_gains in the volume one; the accumulator comes with the first volume.
   spec R06 T09: it was assembly (x87) */
/* 0x568140 */
void __cdecl mixer_mono_attach_gain_setter(void *ctxp, void **acc_slot, void **vol_slot)
{
    MixMonoVol *ctx = ctxp;

    MV_ACC(ctx) = acc_slot;
    MV_VOL(ctx) = vol_slot;
    *vol_slot = (void *)(uintptr_t)mixer_mono_set_gains;
}

/* gains = volume * g_mixer_mono_vol_scale; installs the accumulator that fits (0 is silent, 0x7f unity).
   spec R06 T09: it was assembly (x87) */
/* 0x56815e */
void __cdecl mixer_mono_set_gains(void *ctxp, int left, int right)
{
    MixMonoVol *ctx = ctxp;
    uintptr_t fn;               /* a function pointer (R09b T09: was unsigned int) */

    ctx->gain_l = (float)((double)left * g_mixer_mono_vol_scale);
    ctx->gain_r = (float)((double)right * g_mixer_mono_vol_scale);
    if (left == 0)
        fn = right == 0 ? (uintptr_t)mixer_mix_nop : (uintptr_t)mixer_mix_mono_right_only;
    else if (right == 0)
        fn = (uintptr_t)mixer_mix_mono_left_only;
    else if (left == 0x7f)
        fn = right == 0x7f ? (uintptr_t)mixer_mix_mono_full_lr
                           : (uintptr_t)mixer_mix_mono_left_full_right_partial;
    else if (right == 0x7f)
        fn = (uintptr_t)mixer_mix_mono_left_partial_right_full;
    else
        fn = (uintptr_t)mixer_mix_mono_partial_lr;
    *MV_ACC(ctx) = (void *)fn;
}

/* the accumulators: n mono samples of src added to the n stereo frames of dst, to each channel times its gain
   (partial) or as they are (full). spec R06 T09: it was assembly (x87) */
/* 0x5681ee */
void __cdecl mixer_mix_mono_partial_lr(void *ctxp, int n, float *src, float *dst)
{
    MixMonoVol *ctx = ctxp;
    int k;

    for (k = 0; k < n; k++) {
        dst[2 * k] = src[k] * ctx->gain_l + dst[2 * k];
        dst[2 * k + 1] = src[k] * ctx->gain_r + dst[2 * k + 1];
    }
}

/* 0x56827e */
void __cdecl mixer_mix_mono_full_lr(void *ctxp, int n, float *src, float *dst)
{
    int k;

    (void)ctxp;
    for (k = 0; k < n; k++) {
        dst[2 * k] = dst[2 * k] + src[k];
        dst[2 * k + 1] = dst[2 * k + 1] + src[k];
    }
}

/* 0x5682ed */
void __cdecl mixer_mix_mono_left_only(void *ctxp, int n, float *src, float *dst)
{
    MixMonoVol *ctx = ctxp;
    int k;

    for (k = 0; k < n; k++)
        dst[2 * k] = src[k] * ctx->gain_l + dst[2 * k];
}

/* 0x568369 */
void __cdecl mixer_mix_mono_right_only(void *ctxp, int n, float *src, float *dst)
{
    MixMonoVol *ctx = ctxp;
    int k;

    for (k = 0; k < n; k++)
        dst[2 * k + 1] = src[k] * ctx->gain_r + dst[2 * k + 1];
}

/* 0x5683e6 */
void __cdecl mixer_mix_mono_left_partial_right_full(void *ctxp, int n, float *src, float *dst)
{
    MixMonoVol *ctx = ctxp;
    int k;

    for (k = 0; k < n; k++) {
        dst[2 * k] = src[k] * ctx->gain_l + dst[2 * k];
        dst[2 * k + 1] = src[k] + dst[2 * k + 1];
    }
}

/* 0x56846b */
void __cdecl mixer_mix_mono_left_full_right_partial(void *ctxp, int n, float *src, float *dst)
{
    MixMonoVol *ctx = ctxp;
    int k;

    for (k = 0; k < n; k++) {
        dst[2 * k] = src[k] + dst[2 * k];
        dst[2 * k + 1] = src[k] * ctx->gain_r + dst[2 * k + 1];
    }
}

/* 0x5684f1 */
void __cdecl mixer_mix_nop(void *ctxp, int n, float *src, float *dst)
{
    (void)ctxp; (void)n; (void)src; (void)dst;
}
