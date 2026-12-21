/* seg478: sound mixer, nearest-neighbour resampler of 64-bit frames (mix_rs_nn64_*: stereo float), cdecl.
   spec R06 T09: it was assembly, now C. */
#include "nfs4.h"

/* it lives in a mixer channel (g_mx_chans + 0xd64, data block, i686 layout): the slots through DPTR (ptr64) */
typedef struct RsNn64 {
    unsigned int frac;          /* 0x00 16-bit fraction of the source position */
    int step;                   /* 0x04 16.16 */
    unsigned int last[2];       /* 0x08 frame repeated at the start of the next call (has_last) */
    int has_last;               /* 0x10 */
    DFIELD(void **, slot[3]);   /* 0x14 set_step, count_in, proc */
} RsNn64;

/* 0x57b7d0 */
int __cdecl mix_rs_nn64_init(void *rsp, void **s0, void **s1, void **s2)
{
    RsNn64 *rs = rsp;

    rs->frac = 0;
    rs->has_last = 0;
    *s0 = (void *)(uintptr_t)mix_rs_nn64_set_step;
    DPTR(void **, rs->slot[0]) = s0;
    *s1 = (void *)(uintptr_t)mix_rs_nn64_count_in;
    DPTR(void **, rs->slot[1]) = s1;
    *s2 = (void *)(uintptr_t)mix_rs_nn64_proc;
    DPTR(void **, rs->slot[2]) = s2;
    return 0;
}

/* 0x57b810 */
int __cdecl mix_rs_nn64_set_step(void *rsp, int step)
{
    ((RsNn64 *)rsp)->step = step;
    return 0;
}

/* source frames needed for n output frames */
/* 0x57b825 */
int __cdecl mix_rs_nn64_count_in(void *rsp, int n)
{
    RsNn64 *rs = rsp;

    if (rs->step < 0x10000)
        return (int)(((unsigned int)rs->step * (unsigned int)(n - 1) + rs->frac) >> 16) + 1 - rs->has_last;
    if (rs->step > 0x10000)
        return (int)(((unsigned int)rs->step * (unsigned int)n + rs->frac) >> 16) - rs->has_last;
    return n;
}

/* n output frames into *outp (step 1.0: *outp = src). As mix_rs_nn32_proc, with frames of 8 bytes (src rounded
   down to 8). The original kept ESP in g_mix_nn64_esp_save to use it as a register; the C does not touch it.
   spec R06 T09: it was assembly */
/* 0x57b86b */
void __cdecl mix_rs_nn64_proc(void *rsp, int n, void *src, unsigned int **outp)
{
    RsNn64 *rs = rsp;
    unsigned int *d = *outp, *end = *outp + 2 * n;
    unsigned int pos = rs->frac << 16, fstep = (unsigned int)rs->step << 16, istep = (unsigned int)rs->step >> 16;
    unsigned int idx, old;
    const unsigned char *base = (const unsigned char *)((size_t)src & ~(size_t)7);

    if (rs->step == 0x10000) {
        *outp = src;
        return;
    }
    g_mix_nn64_last_a = rs->last[0];
    g_mix_nn64_last_b = rs->last[1];
    if (rs->has_last == 1) {
        idx = 0;
        do {
            d[0] = g_mix_nn64_last_a;
            d[1] = g_mix_nn64_last_b;
            d += 2;
            old = pos;
            pos += fstep;
            idx += istep + (pos < old);
        } while (idx == 0);
    }
    idx = 0;
    do {
        d[0] = ((const unsigned int *)(base + (size_t)idx * 8))[0];
        d[1] = ((const unsigned int *)(base + (size_t)idx * 8))[1];
        d += 2;
        old = pos;
        pos += fstep;
        idx += istep + (pos < old);
    } while (d < end);
    rs->frac = pos >> 16;
    if ((int)istep < rs->step) {
        rs->has_last = 0;
    } else {
        rs->has_last = 1;
        rs->last[0] = d[-2];
        rs->last[1] = d[-1];
    }
}
